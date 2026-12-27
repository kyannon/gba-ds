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

**MMZ-2. The status page during play.** While a stage is played, bosses and the base included, the second screen shows the pause menu's first page: Zero's face, lives, level, health, code name, crystals, play time and weapons. It follows a hit, a weapon change or a longer health bar at once, the rest about once a second. Cyber-elves carried, elements and sub-tanks are on it as the game draws them. It's the same however long Zero's health is (16 at the start, 32 at most, with Nurse elves), and in every mission and area, in HARD mode too. These are left out:
- the buttons named along the bottom (ELF LIST L, R OPTION) and the arrows beside them, their plates left empty
- the green light that goes on and off behind MAIN
- the line of words at the bottom, which is about the choice that light is on ("Your main weapon."), its bar left empty

**MMZ-3. The player's own pause menu.** While the player has the status page open, the second screen shows the menu's ELF LIST page instead, without the buttons named along the bottom. It's the page as it opens, on its first kind of Cyber-elf (Nurse). When the player turns to ELF LIST or OPTION, the second screen shows the status page again. The change comes as the page starts to slide, and, on opening and closing the menu, while both screens are black.

**MMZ-4. The logo.** The second screen shows the logo from power-on through the title, choosing a file there, a new game's opening until Zero can be moved, the story's full-screen pictures, and the credits. After a picture or the credits, the status page is back at once. Quitting to the title forgets the status page, and so does a new game's opening with no title before it (a cleared file loaded in the base). RETRY at the start of the first mission isn't an opening: the status page stays. A state saved while the logo was up, in the middle of a conversation say, brings the logo back until the menu can be opened.

**MMZ-5. Held where the menu can't be opened.** In a conversation with the stage still in view, a boss's WARNING, MISSION START and MISSION COMPLETED, GAME OVER, CONTINUE?, RESULT and the save screens, the trans server's menu, its area list and its screens for elves, choosing a mission, and while a Cyber-elf used is at work, the second screen keeps the status page from just before.

**MMZ-6. Fades to and from black and white.** When the game screen fades to black or white, or back from either, the second screen does too, step for step, whatever it shows: a boss's explosion, the end of a mission. It stays black or white as long as the game screen does, also while the game shows only a few words on black. From white to black, it goes through the same greys. A red alarm's tint isn't followed. (Until the owner's device reports of Dec 26, 2026, white wasn't followed.)

**MMZ-7. No health bar on the game screen.** Zero's health bar and the weapons under it, at the left edge, aren't drawn on the game screen, however long the bar is, and not for a frame when the game slows down. Everything else there stays: a boss's bar at the right edge, words, portraits. What the bar covered is drawn whole, the level and everything moving in it: Zero, enemies, lifts, machines. (Until the owner's device reports of Dec 26, 2026, whatever moved behind the bar had a hole in the bar's shape.)

**MMZ-8. One screen.** With one screen the health bar stays where the game draws it.

## Addresses

The same in both releases (`tools/romxref.py`, then tried in each). Found by comparing the owner's recording and the TAS at the moments the rules name, then tracing the values over every frame of both.

- **`0x020236E0`** four bytes, where the game is. The first is 0 for the title and play, 1 for the pause menu. The second is the step in it:
  - with 0: 0 power-on and title, 2 a stage loading, 3 a stage and its scenes, 4 fading out to the menu, 5 back from it, 6 CONTINUE?, 7 RESULT, 8 the credits. After QUIT THE GAME the title runs with 6 still there, so the title is also told by BG2 in 256 colours (BG2CNT bit 7), which play never has.
  - with 1: 0 opening, 1 open, 2 closing.
- **`0x020240CC`** the pause menu's page: 0 status, 1 OPTION, 2 ELF LIST. It changes as the slide starts.
- **`0x020236EC`** BG0's tile map, a frame ahead of the screen. The health bar is its columns 0 to 2, palette 1, down to row 15. Its top row is row 5 at first, one higher for every 4 more of health's most, row 1 at 32; it's up when a row's first two tiles are `0x1200` and `0x1201`. Where the game slows down, a frame can find this map emptied and not filled again yet, so the screen's own map (BG0CNT's, in video memory) counts too. Portraits (palette 1 too) start at column 1, the boss's bar is columns 28 and 29.
- **`0x03001BA0`** three bytes, how far red, green and blue are faded: 0 black, 32 as they are, 64 white. A frame ahead of the screen. `0x030017A0` has the 512 colours before the fade.
- **Full-screen pictures** are BG1 in 256 colours (BG1CNT bit 7) with the step at 3.
- Between scenes the fade's count is back at 32 while the screen is black, with BG1 to BG3 off: the plain backdrop's colour says how lit it is then.
- **`0x02022B60`** the mission, 1 to 16 (0: the base and the areas). **`0x02022B7C`** where Zero is kept, 0 before he's in the first mission. A new game's opening is the first mission's full-screen pictures with 0 there.
- **For tests only** (from the game's public cheat codes, and by watching what changes): `0x0202B723` health's most, `0x0202B62C` health, `0x0202B71B` / `0x0202B71C` sub-tanks and what's in them, `0x0202B728` weapons and elements, `0x0202B744` elves had, `0x0202B78A` elves grown, `0x0202B720` the three carried, `0x0202B79E` crystals, `0x0202B5EC` / `0x0202B5F0` Zero's place, `0x0202CC3C` a boss's health. `0x020236E2` set to 2 opens the trans server anywhere; `0x0202A6C4` is its list (areas 0 to 7). `0x0202A574` is the mission to start: set on CONTINUE?, RETRY starts that mission at its boss.
- MAIN's light: 48 frames, 16 of them off. ELF LIST's panel and heart glow; both start again as the menu opens, so each capture finds them alike. A capture runs 104 frames, more from the player's own menu, which is closed first.

## Not covered yet

- **A long slowdown:** the bar's flicker (MMZ-7) was only seen with Zero held inside a wall by a test. The runs have slow frames, 14 in all, one at a time, where it never showed. No case.
- **The unlockable mode with every elf (Jackson mode):** not reached. Taken to be alike.
- **The New 3DS:** its emulator can't take part of a layer off the screen, so Zero's health bar stays there (MMZ-7). Not tried on it.

## How the states were made

From the owner's recording of Dec 26, 2026 (`movies/mega-man-zero/2026-12-26-first-mission.gbrec`), the TAS beside it (`us-*-ahead`, `us-white-to-black`), and buttons pressed from those. `us-lift`, `us-golem`, `us-explosion-ahead` and `us-mission-end-ahead` are from the owner's bug reports of the same day, a little before the moment reported. Japan's: from power-on, A pressed through the opening. On Dec 27, 2026, with the memory changed as "Addresses" says: `us-long-bar`, `us-all-set`, `us-elves`, `us-areas`, `us-leviathan`, `jp-boss`; by play from such moments: `jp-new-game`, `us-first-retry`, `us-hard-words`.

**The review of Dec 27, 2026.** A robot (a private build, not in the repo) ran, fought and talked through all sixteen missions in the USA release and eleven of them in Japan's, from their starts and from their bosses, pausing now and then, with both screens looked at. It crossed the eight areas, the base, HARD mode, saving, loading and the ending. In fifteen missions the game screen was held against the same run with the bar left on, picture by picture: only the bar differed. `us-talk-logo.ss` was saved by GBA DS itself with the logo up.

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
