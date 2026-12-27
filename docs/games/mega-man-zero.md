# Mega Man Zero (Rockman Zero in Japan)

| | |
|---|---|
| Releases | `AZCE` Mega Man Zero (USA and Europe, one release) · `ARZJ` Rockman Zero (Japan): the same screens and the same RAM |
| Dumps | `AZCE` cartridge `9707d2a1` (tested), Virtual Console `9c77209c` · `ARZJ` cartridge `ff2a67b1` (tested), Virtual Console `e85a6525` |
| Profile | `src/profiles.c`: the `AZCE` entry (`mmz_pages`) |
| Tests | `tests/regress/mega-man-zero.json` (`tools/regress.py mega-man-zero`) |
| Toggle | `views`, `HELD`: the status page and ELF LIST (MMZ-2, MMZ-3), both taken together · GEN-14 |
| Status | in progress on `game/mega-man-zero` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mega-man-zero`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The pause menu's first page says everything about Zero: his health, lives, level, crystals and weapons. A two-screen GBA would have kept it in sight, so it's on the second screen during play, as the game draws it (Philosophy 1, 3 and 4). The health bar at the left edge of the game screen says the same again, so it goes. While the player has that page open himself, the second screen has the menu's ELF LIST, so nothing is on both screens (Philosophy 2). The owner asked for all of this on Dec 26, 2026.

## Rules

**MMZ-1. Logo.** The logo is the title screen's: MEGAMAN ZERO over its big Z (ROCKMAN ZERO in Japan), without the black behind it, PRESS START or the copyright lines.

**MMZ-2. The status page during play.** While a stage is played, bosses and the base included, the second screen shows the pause menu's first page: Zero's face, lives, level, health, code name, crystals, play time and weapons. It follows a hit or a new weapon at once, the rest about once a second. These are left out:
- the buttons named along the bottom (ELF LIST L, R OPTION) and the arrows beside them, their plates left empty
- the green light that goes on and off behind MAIN
- the line of words at the bottom, which is about the choice that light is on ("Your main weapon."), its bar left empty

**MMZ-3. The player's own pause menu.** While the player has the status page open, the second screen shows the menu's ELF LIST page instead, without the buttons named along the bottom. It's the page as it opens, on its first kind of Cyber-elf (Nurse). When the player turns to ELF LIST or OPTION, the second screen shows the status page again. The change comes as the page starts to slide, and, on opening and closing the menu, while both screens are black.

**MMZ-4. The logo.** The second screen shows the logo from power-on through the title, a new game's opening until Zero can be moved, the story's full-screen pictures, and the credits. After a picture, the status page is back at once. Quitting to the title forgets the status page. A state saved while the logo was up, in the middle of a conversation say, brings the logo back until the menu can be opened.

**MMZ-5. Held where the menu can't be opened.** In a conversation with the stage still in view, a boss's WARNING, MISSION START and MISSION COMPLETED, GAME OVER, CONTINUE?, RESULT and the save screens, the second screen keeps the status page from just before.

**MMZ-6. Fades to and from black and white.** When the game screen fades to black or white, or back from either, the second screen does too, step for step, whatever it shows: a boss's explosion, the end of a mission. It stays black or white as long as the game screen does, also while the game shows only a few words on black. From white to black, it goes through the same greys. A red alarm's tint isn't followed. (Until the owner's device reports of Dec 26, 2026, white wasn't followed.)

**MMZ-7. No health bar on the game screen.** Zero's health bar and the weapons under it, at the left edge, aren't drawn on the game screen. Everything else there stays: a boss's bar at the right edge, words, portraits. What the bar covered is drawn whole, the level and everything moving in it: Zero, enemies, lifts, machines. (Until the owner's device reports of Dec 26, 2026, whatever moved behind the bar had a hole in the bar's shape.)

**MMZ-8. One screen.** With one screen the health bar stays where the game draws it.

## Addresses

The same in both releases (`tools/romxref.py`, then tried in each). Found by comparing the owner's recording and the TAS at the moments the rules name, then tracing the values over every frame of both.

- **`0x020236E0`** four bytes, where the game is. The first is 0 for the title and play, 1 for the pause menu. The second is the step in it:
  - with 0: 0 power-on and title, 2 a stage loading, 3 a stage and its scenes, 4 fading out to the menu, 5 back from it, 6 CONTINUE?, 7 RESULT, 8 the credits. After QUIT THE GAME the title runs with 6 still there, so the title is also told by BG2 in 256 colours (BG2CNT bit 7), which play never has.
  - with 1: 0 opening, 1 open, 2 closing.
- **`0x020240CC`** the pause menu's page: 0 status, 1 OPTION, 2 ELF LIST. It changes as the slide starts.
- **`0x020236EC`** BG0's tile map, a frame ahead of the screen. The health bar is its columns 0 to 2, rows 5 to 15, palette 1; it's up when the first two tiles of row 5 are `0x1200` and `0x1201`. Portraits (palette 1 too) start at column 1, the boss's bar is columns 28 and 29.
- **`0x03001BA0`** three bytes, how far red, green and blue are faded: 0 black, 32 as they are, 64 white. A frame ahead of the screen. `0x030017A0` has the 512 colours before the fade.
- **Full-screen pictures** are BG1 in 256 colours (BG1CNT bit 7) with the step at 3.
- Between scenes the fade's count is back at 32 while the screen is black, with BG1 to BG3 off: the plain backdrop's colour says how lit it is then.
- MAIN's light: 48 frames, 16 of them off. ELF LIST's panel and heart glow; both start again as the menu opens, so each capture finds them alike. A capture runs 104 frames, more from the player's own menu, which is closed first.

## Not covered yet

- **ELF LIST with Nurse elves in it:** none of the runs has any. The owner's second recording has an elf under Hacker, which the second screen's page (Nurse) doesn't show.
- **The trans server's menu and its screens for feeding and downloading elves:** the status page is held on the second screen. Seen in the owner's second recording, with no case of their own.
- **Japan** was played up to the first fight; its later stages are taken to be alike.
- **Hard mode and the mini-games** after the ending.
- **The New 3DS:** its emulator can't take part of a layer off the screen, so Zero's health bar stays there (MMZ-7). Not tried on it.

## How the states were made

From the owner's recording of Dec 26, 2026 (`movies/mega-man-zero/2026-12-26-first-mission.gbrec`), the TAS beside it (`us-*-ahead`, `us-white-to-black`), and buttons pressed from those. `us-lift`, `us-golem`, `us-explosion-ahead` and `us-mission-end-ahead` are from the owner's bug reports of the same day, a little before the moment reported. Japan's: from power-on, A pressed through the opening. `us-talk-logo.ss` was saved by GBA DS itself with the logo up.

## For the merge

**Shared code changed:** `hud.fadeLit` (second.c `second_fade_all` and `second_fade_white`: a profile's own reading of the game's fade, to black and to white), and a HUD split with only a `key` (hud.c `update_hud`). No other game uses either. In emu.c, the picture put where a `key`'s pixels were has the game's sprites in it when none of them belong to the second screen (`key_draw_scanline`, `key_sync`, `split_oam`): the other game whose `key` goes to the second screen, `toca-world-touring-cars`, is unchanged.

**Changelog line:** Mega Man Zero (Rockman Zero in Japan): the pause menu's status page is on the second screen while you play, with your health, lives, crystals and weapons, and the health bar is gone from the game screen. Pause, and the second screen shows your Cyber-elf list instead.

**Wiki section:**

### Mega Man Zero (Rockman Zero in Japan)

- **During play:** the pause menu's status page, with Zero's health, lives, level, crystals, play time and weapons. The health bar leaves the game screen.
- **Paused:** the Cyber-elf list. Turn to the list or the options yourself, and the status page is back on the second screen.
- **Conversations:** the status page stays as it was.
- **Title, full-screen story pictures and credits:** the logo.
- **Known limits:** the Cyber-elf list always shows its first kind, Nurse. On the New 3DS the health bar stays on the game screen.
