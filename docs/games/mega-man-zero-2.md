# Mega Man Zero 2 (Rockman Zero 2 in Japan)

| | |
|---|---|
| Releases | `A62E` Mega Man Zero 2 (USA) · `A62P` Megaman Zero 2 (Europe) · `A62J` Rockman Zero 2 (Japan): the same screens and the same RAM |
| Dumps | `A62E` cartridge `ce1e37bb` (tested), Virtual Console `30d051fe` · `A62P` cartridge `29a14b59` (tested), Virtual Console `d76f2d1c` · `A62J` cartridge `9b5c8a4c` (tested), Virtual Console `b88847aa` |
| Profile | `src/profiles.c`: the `A62E` entry (`mmz_pages`, with this game's row in `mmzGames`) |
| Tests | `tests/regress/mega-man-zero-2.json` (`tools/regress.py mega-man-zero-2`) |
| Toggle | `views`, `HELD`: the status page and the Cyber-elves' page (MMZ2-2, MMZ2-3), both taken together · GEN-14 |
| Status | on its branch, not in a release yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mega-man-zero-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The same as [Mega Man Zero](mega-man-zero.md)'s, whose engine this game has: the pause menu's first page says everything about Zero, so a two-screen GBA would have kept it in sight, and the health bar on the game screen says the same again, so it goes. The owner asked for it on Dec 27, 2026.

## Rules

**MMZ2-1. Logo.** The logo is the title screen's: MEGAMAN ZERO 2 over its big Z (without the Z in Europe, ROCKMAN ZERO 2 in Japan), without the black behind it, PRESS START or the copyright lines.

**MMZ2-2. The status page during play.** While a stage is played, bosses and the base included, the second screen shows the pause menu's first page: Zero's face, lives, level, health, code name, crystals, play time, his weapons, element, Cyber-elf and Sub Tanks. It follows a hit, a weapon change or a longer health bar at once, the rest about once a second. These are left out:
- the buttons named at the bottom left and top right (ELF LIST L, R FORM) and the arrows beside them, their plates left empty
- the green light that goes on and off behind MAIN
- the line of words at the bottom, which is about the choice that light is on ("Your main weapon."), its bar left empty

**MMZ2-3. The player's own pause menu.** While the player has the status page open, the second screen shows the menu's ELF LIST page: the elves Zero has, on its first kind (Nurse), as it opens, without the buttons named along the bottom. When the player turns to ELF LIST, FORM or OPTION, the second screen shows the status page again. The change comes as the page starts to slide, and, on opening and closing the menu, while both screens are black.

**MMZ2-4. The logo.** The second screen shows the logo from power-on through the title and its demos, choosing a file there, a new game's opening until Zero can be moved (it's played out in a stage, not in pictures), the story's full-screen pictures, and the credits. After a picture, the status page is back at once. Going back to the title, after GAME OVER or the ending, forgets the status page.

**MMZ2-5. Held where the menu can't be opened.** GAME OVER and its choices, the save screens, Ciel's and the operator's words, choosing a mission, the trans server, MISSION START, WARNING and the results (the last three not reached by a test): the second screen keeps the status page from just before.

**MMZ2-6. Fades to and from black and white.** When the game screen fades to black or white, or back from either, the second screen does too, step for step, whatever it shows. It stays black or white as long as the game screen does, also while the game shows only a few words on black; the credits, all words, keep the logo lit. A red alarm's tint isn't followed.

**MMZ2-7. No health bar on the game screen.** Zero's health bar and the weapons under it, at the left edge, aren't drawn on the game screen, however long the bar is. Everything else there stays: a boss's bar at the right edge, words, portraits. What the bar covered is drawn whole.

**MMZ2-8. One screen.** With one screen the health bar stays where the game draws it.

## Addresses

The first game's, found again here (`tools/romxref.py` and by comparing RAM), then tried in each release. Its page says what each is for.

- **`0x0202F8E0`** four bytes, where the game is. The first is 0 for the title and play, 1 for the pause menu, 4 for Game Link. The second is the step in it: with 0: 0 power-on and title, 3 a stage loading, 4 a stage and its scenes, 5 fading out to the menu, 6 back from it, 7 a life lost, 8 GAME OVER, 9 a hidden list of stages (for tests), 10 the end of the credits, 11 the save after them; with 1: 0 opening, 1 open, 2 closing.
- **`0x020306C4`** the pause menu's page: 0 status, 1 FORM, 2 OPTION, 3 ELF LIST. It changes as the slide starts.
- **`0x0202F8F8`** BG0's tile map, a frame ahead of the screen. The health bar is where the first game has it, with the same two first tiles.
- **The title** is told by BG2CNT `0x0485`, its opening titles by BG3CNT `0x4807`, whatever the step says.
- **For tests only:** `0x0202EC30` the stage. `0x0202F8E1` set to 9 (and the byte after it to 0) in the base opens the hidden list of stages: DOWN and A.
- **`0x03002EC0`** three bytes, how far red, green and blue are faded: 0 black, 32 as they are, 64 white. A frame ahead of the screen. `0x03002AC0` has the 512 colours before the fade.
- **Full-screen pictures** are BG1 in 256 colours (BG1CNT bit 7) with the step at 4. The credits have the same layer setup with none of BG1 to BG3 on, and words on BG0.
- MAIN's light: 48 frames, 16 of them off.

## Not covered yet

- **The recorded run (TAS):** its author played it on a test version of BizHawk with no number. On 2.2, 2.2.2 and 2.3's emulators it dies early, so it was no use.
- **Bosses, the ending and its credits:** not reached. Taken to be as in the first game and Zero 3 and 4, whose code is the same.
- **Other forms' looks on the status page:** only seen as the saves have them.
- **The New 3DS:** its emulator can't take part of a layer off the screen, so Zero's health bar stays there (MMZ2-7). Not tried on it.

## How the states were made

From the owner's saves of Dec 27, 2026 (`mega-man-zero-2.26501`, made for the USA release: Europe's and Japan's load it too), then buttons pressed. The stages: the game's own hidden list of them, opened by changing the step ("Addresses").

On Dec 27, 2026 a robot (random buttons, right most of the time, START now and then) played 90 seconds of each of the USA release's sixteen stages and the base, with both screens looked at every 4 seconds: nothing wrong seen.

## For the merge

**Shared with Mega Man Zero:** its code in `src/profiles.c` (`mmz_*`) now takes its addresses from a table with a row for each game. The first game's row has what it had, and its 37 cases pass unchanged: run `mega-man-zero` at the merge too. No code outside `profiles.c` changed. Zero 2, 3 and 4 are on one branch, `game/mega-man-zero-2`, and are merged together.

**Changelog line:** **Mega Man Zero 2** (Rockman Zero 2 in Japan): the pause menu's status page is on the second screen while you play, with your health, lives, crystals, weapons, Cyber-elf and Sub Tanks, and the health bar is gone from the game screen. Pause, and the second screen shows your Cyber-elf list instead.

**Known issues line:** Mega Man Zero 2: on the New Nintendo 3DS, the health bar stays on the game screen, and the game hasn't been tried there.

**Wiki section:**

### Mega Man Zero 2

The USA and European releases, and Rockman Zero 2 in Japan.

- **During play:** the pause menu's status page: Zero's face, lives, level, health, code name, crystals, play time, his weapons, element, Cyber-elf and Sub Tanks. The health bar and the weapon icons under it leave the game screen.
- **Paused:** the menu's ELF LIST page: the elves Zero has, on its first kind (Nurse), as it opens. Turn to another page yourself, and the status page is back on the second screen.
- **Conversations, results and the base's menus:** the status page stays as it was.
- **Title, a new game's opening until Zero can be moved (it's played out in a stage, not in pictures), full-screen story pictures and credits:** the logo.
- When the game screen fades to black or white, the second screen fades with it.
