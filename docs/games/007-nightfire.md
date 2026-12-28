# 007: NightFire

| | |
|---|---|
| Releases | `A7OE` USA and Europe (one cartridge for both; English, French, German) |
| Dumps | `A7OE` cartridge `56c83c16` (tested) |
| Profile | `src/profiles.c`: the `A7OE` entry; what it needs is in `src/nightfire.inc` |
| Tests | `tests/regress/007-nightfire.json` (`tools/regress.py 007-nightfire`) |
| Toggle | `none`: one picture, the Objectives page (GEN-14) |
| Status | new, on its branch `game/007-nightfire`: tried on the device once (Dec 28, 2026); the fades and the objectives were put right since then, not tried there yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list 007-nightfire`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

NightFire keeps a mission's objectives on a page of START's menu, with plenty of room under the text. The HUD goes there with it, as in [Everything or Nothing](007-everything-or-nothing.md).

- **The page is the game's own (Philosophy 4)**, without the "A Continue" in the bar at its foot: a prompt for a button that does something else in play would be wrong there (Philosophy 2).
- **What you aim with stays (Philosophy 2).** The crosshair, the weapon, the messages ("New Objective") and the weapons that slide past at the left as you change stay on the game screen.

## Rules

**NF-1. Logo.** The logo is the 007 NIGHTFIRE of the bar on top of the menus, cut out of the bar, without its two TM signs.

**NF-2. In a mission: the Objectives page.** While you play, the second screen shows START's Objectives page, taken again about every three seconds, always with the dots before the objectives lit. The bar at its foot has no "A Continue"; its colours are carried across where the words were.

**NF-3. The HUD on it.** The health dial, the ammunition and the weapon's picture leave the game screen and are along the page's bottom at one and a half times their size, the dial at the left, the others at the right.

**NF-4. Paused: all of it stays.** While START's menu or one of its pages is open, your own Objectives too, the second screen stays as it is.

**NF-5. Everywhere else: the logo.** The language screen, the menus, the mission list, the briefings, Mission Failed and a mission's end show the logo.

**NF-6. Two-stick controls.** With **FPS** under Controls (GEN-36): the left stick walks and sidesteps; the right stick turns; R1 fires, and acts on what's in front of you, as the game's A does; the bottom button jumps; the right button ducks; the left button and SELECT reload; the top button takes the next weapon. L1 aims while held: the right stick then looks up and down too, and you stand still. Under water and in space, the right stick looks every way, and the left stick pushed up or the bottom button goes forward. It reads the game's own list of buttons, so it works with every setting in Controls.

**NF-7. Fades.** When Bond dies, and wherever else the game fades out, the second screen fades with it, the page and the HUD together. After the black, the logo comes up with Mission Failed.

## Addresses

- `0x03007ED4` (32 bits): `0x08009997` in a mission, paused or not.
- `0x03007E04`: the page that is up, always at `0x0800Bxxx` in the menu, `0x0800BD5B` on Objectives; in play never there (checked on all 9031 frames of a recorded session). It's the pause. `0x03007E60` was asked too at first; in a mission's second area it holds something else, so the objectives weren't taken again there.
- `0x020232D0`: the buttons for each thing, a halfword each: 0 to 3 the D-pad, 4 fire, 5 aim, 6 and 7 next and previous weapon, 8 the button held for those, jumping and ducking, 9 jump, 10 duck, 11 and 12 sidestep, 14 reload, 15 thrust.
- `0x02027318` (a halfword): 0 on foot, 2 or 3 floating.
- The HUD is sprites of priority 0, told by place and size, as the weapon and the crosshair have the same priority: the dial 32x32 at 4,124; the ammunition 8x8 pieces on row 140; the weapon's picture 32x32 at 208,128.
- The dots before the objectives glow and fade every 68 frames: the page is taken at their brightest.

## Not covered yet

- **A page with many objectives.** Four lines of text clear the health dial; a fifth would run into it. Missions 1, 7 and 8 were seen, with one or two lines.
- **Missions 2 to 6, driving or other play modes, and a mission's end** weren't reached. The mission in space (9) was seen only until it fails, which it does within seconds from the state used here.
- **The recorded run given with the game** doesn't play in GBA DS's emulator: it stops at the JV Games screen.

## For the merge

- **Changelog (New games):** **007: NightFire**: the mission's objectives on the second screen, with your health, ammunition and weapon. With two analog sticks, pick **FPS** controls: left stick to move, right stick to turn, R1 to fire, L1 to aim.
- **Wiki, Supported games:** 007: NightFire (USA, Europe). In a mission: the Objectives page, with health, ammunition and weapon. Controls: GBA or FPS (two sticks).
- **Philosophy, exceptions:** the HUD at one and a half times its size; the two-stick controls (GEN-36), in the exceptions list beside the four-button and SNES layouts (written on the shared branch).
