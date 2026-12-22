# Kirby Tilt 'n' Tumble (Korokoro Kirby in Japan)

| | |
|---|---|
| Releases | `c8kl` USA (Game Boy Color) · `c49u` Japan (Korokoro Kirby) |
| Dumps | `c8kl` cartridge `e541acf1` (tested) · `c49u` cartridge `c0face3d` (tested) |
| Profile | `src/profiles.c`: the `c8kl` entry (logo-only, `tiltDial` on a Game Boy tilt cartridge); `c49u` is a variant of it (`ktt_jpn`). The tilt is GB-17's (`src/gb_tilt.inc`), the modes, buttons and leaning logo Yoshi Topsy-Turvy's (`src/ww_twisted.inc`) |
| Tests | `tests/regress/kirby-tilt-n-tumble.json` (`tools/regress.py kirby-tilt-n-tumble`) |
| Toggle | `none`. The contextual toggle's hotkey is the Touch / Tilt switch's too (KTT-5) · GEN-14 |
| Status | on its branch, `game/kirby-tilt-n-tumble` (on `gb-logos`, GB-3's logo, and `game/yoshi-topsy-turvy`, the modes) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list kirby-tilt-n-tumble`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) and the [Game Boy rules](../GAME-BOY.md).

Kirby rolls where the Game Boy Color is tipped: its cartridge (MBC7) feels tipping left and right **and** forward and back, like a marble maze. The owner asked for WarioWare: Twisted!'s modes, as Yoshi Topsy-Turvy has them; a dial turns only one way, so here Touch mode is a drag that tips the console towards the finger both ways (the owner's choice, Dec 20, 2026).

## Rules

**KTT-1. Logo.** The logo is the title's lettering on its cloud: KIRBY Tilt 'n' Tumble with Kirby, his motion lines and its ™ (USA), コロコロカービィ with Kirby on his little clouds and its ™ (Japan), the cloud whole with all its colours: its white, its outline, and the light blue of its shading and of the dither along its bottom, which is the sky's colour but the cloud's (the owner's note, Dec 21: rows at the bottom and the cloud's inner detail were missing). Left out: the sky, Japan's sparkles, GAME START, OPTIONS, the lower clouds and the copyright lines. Taken past the "hold your Game Boy flat, then press A" screen (A, the sensor level) and the intro (START), at frame ~1190 (GB-3).

**KTT-2. The second screen: the logo, leaning.** Everywhere in the game, the second screen is the logo at full strength on white, centred, turned with the left-and-right tipping the game is given: 35 degrees clockwise for the right edge all the way down, in proportion between, upright when level; and moved up or down with the forward and back tipping: up as the top edge goes down (the way Kirby rolls), 20 of the GBA's pixels at a full tip, and down with the flick (the owner's note, Dec 21).

**KTT-3. Tilt mode.** Every start and every load of a state is in Tilt mode: the left stick tips the console both ways and R flicks it (GB-17); a touch on the second screen is as in any game (a tap opens the pause menu), except on the **Touch** button along its top. However quickly the stick or a finger moves, the forward reading the game is given falls at most 8 counts a frame (a full tip in 8 frames): the game jumps when the console's top edge is jerked up, and a stick let go or a finger lifted after a drag upwards made that jerk at once (the owner's note, Dec 21: lifting the finger made Kirby jump). Only R's flick, and a tap in Touch mode, jump. Where the stick rests when the game starts (within 35% of its push of the middle) is taken as its centre, and it has a dead zone of 15% round that: a device's stick resting a little off centre doesn't tip the console (the owner's note, Dec 22: Kirby rolled down untouched); the log says where it rests.

**KTT-4. Touch mode.** A tap on Touch (or the contextual toggle's hotkey, HOME + A) goes to Touch mode: a drag on the touchscreen tips the console towards the finger, both ways, as GB-17's drag (32 of the GBA's pixels from where it went down is all the way; level again when it lifts; a **tap** is R's flick, Kirby's jump, set off as the finger lifts: the owner's choice, Dec 21); the stick and R still work. **Tilt** (where Touch was, or the hotkey) goes back, level; **Menu**, in the opposite top corner, opens the pause menu. The bottom strip still brings the quick bar.

**KTT-5. Exceptions.** As Yoshi Topsy-Turvy's YTT-8 and GB-17's drag: the touchscreen tips the game and a tap jumps in Touch mode (no in-game touch, 5), the Touch, Tilt and Menu buttons are GBA DS's own and the logo is drawn turned (2, 4), the second screen is a touch surface (1).

## Addresses

- The cartridge: MBC7 (header 0x147 = 0x22); `emu_set_tilt` (GB-17): counts of its sample, about 0x70 for the earth's pull, x the right edge down, y the top edge down.
- The start: "hold your Game Boy flat, then press A" (takes level as it is), then the intro (START skips it), the title at ~1190. Level 1-1: A and START by turns every 40 frames from the title (GB-17's notes); Japan's last press opens its pause menu (つづける), A closes it.
- The title: the Game Boy's background alone (the sky its backdrop), the lettering above row 93 in the GBA frame (Japan 98).

## Not covered yet

- **The device's own motion sensor:** not read (as for Yoshi and WarioWare).
- **Forward and back on the logo:** not shown (a leaning logo shows left and right only).
- **Later levels, bosses, the mini-games and the ending:** the logo (KTT-2), not looked at one by one.
- **The RetroArch core:** level (GB-17).

## For the merge

Changelog line: "**Kirby Tilt 'n' Tumble** (Korokoro Kirby): the logo on the second screen, leaning as you tilt; Touch mode lets you tip the game by dragging on the touchscreen, as in Yoshi Topsy-Turvy. Game Boy games with second-screen support now show their logo there, as GBA games do."

Wiki section (`wiki/Supported-games.md`):

### Kirby Tilt 'n' Tumble

Tilt with the left stick (R makes Kirby jump). Tap **Touch** on the second screen (or press HOME + A) to tip the game by dragging your finger on the touchscreen instead; **Tilt** goes back and **Menu** opens the pause menu. The game's logo on the second screen leans as you tilt. Works in the USA release and Japan's Korokoro Kirby.
