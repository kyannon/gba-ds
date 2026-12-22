# Yoshi Topsy-Turvy (Yoshi's Universal Gravitation in Europe, Yoshi no Banyuuinryoku in Japan)

| | |
|---|---|
| Releases | `KYGE` USA · `KYGP` Europe (English, German, French, Spanish, Italian; a language list at power-on) · `KYGJ` Japan |
| Dumps | `KYGE` cartridge `e64c265c` (tested) · `KYGP` cartridge `05f4d0aa` (tested) · `KYGJ` cartridge `31594b7a` (tested) |
| Profile | `src/profiles.c`: the `KYGE` entry (logo-only, `tiltDial`: the tilt and the dial, in `src/ww_twisted.inc` with WarioWare: Twisted!'s); `KYGP` and `KYGJ` are variants of it (`yt_eur`, `yt_jpn`: their steps to the title). `emu.c` gives a GBA tilt cartridge its reading (`emu_set_tilt`) |
| Tests | `tests/regress/yoshi-topsy-turvy.json` (`tools/regress.py yoshi-topsy-turvy`) |
| Toggle | `none`: the second screen has no pages or views to turn. The contextual toggle's hotkey is the Touch / Tilt switch's too (YTT-6), whether the Contextual toggle setting is on or not · GEN-14 |
| Status | on its branch, `game/yoshi-topsy-turvy` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list yoshi-topsy-turvy`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules), except where the exceptions below say otherwise.

Yoshi Topsy-Turvy is played by tilting the console: its cartridge has a tilt sensor that feels which way gravity pulls, and turning the GBA like a steering wheel turns Yoshi's world (and every start begins by calibrating it: "tilt until Yoshi stands straight, then press A", once to the right, once to the left). Like WarioWare: Twisted! ([its rules](warioware-twisted.md)), the owner's model for it, its second screen has a job of its own, in two modes, named here and on its buttons **Tilt mode** and **Touch mode**.

- **Tilt mode** (how every game starts): L and R or the left stick turn the console (L and R together flick it). The second screen shows the logo, turned with it, and a **Touch** button.
- **Touch mode**: the touchscreen is a dial. A finger dragged round the second screen's centre turns the console, and the logo with it. A **Tilt** button takes you back, with a **Menu** button in the opposite corner.

## Rules

**YTT-1. Logo.** The logo is the title's lettering (BG1 alone): in the USA YOSHI with its egg and Topsy-Turvy, in Europe YOSHI'S with its egg and Universal Gravitation, in Japan ヨッシーの万有引力 with Yoshi's Universal Gravitation under it, each with its ™; without the scenery, the cherries, PRESS START or the copyright line. It's taken past the tilt sensor's calibration (A through every screen; the sensor taken as it is): USA at frame ~2400 (11 presses), Europe ~2800 (12: its language list, English first, and a health warning first), Japan ~2600 (10).

**YTT-2. The second screen: the logo, turned.** In every part of the game (the calibration, the title, the menus, the story, the levels), the second screen is the logo at full strength on white, centred, turned about its centre to the angle the game is given (YTT-5): clockwise as the console is turned to the right. Level, it's upright.

**YTT-3. Tilt mode.** Every start of the game is in Tilt mode, and so is every load of a state (the mode is never kept). **L** and **R** turn the console left and right while held, about the axis through its screen: from level to 35 degrees in a sixth of a second (10 frames), back to level as fast when let go, so a short press is a small turn (the game reads neither button: the owner's choice, Dec 21, so the D-pad can steer Yoshi meanwhile). The **left stick** does the same: pushed all the way right, 35 degrees to the right, in proportion between, with a small dead zone; with L or R, the two are added (35 degrees at most). In this game the stick presses no D-pad (it still does in the menus and the quick bar). **L and R together** flick it: the top edge lifted hard for 4 frames, then back. The device's own motion sensor isn't read yet.

**YTT-4. Touch mode: the dial.** In Touch mode a finger on the touchscreen (except on the buttons along the top and the strip along the bottom edge, where a swipe up brings the quick bar) turns a dial about the second screen's centre, one for one, as WarioWare's does (WWT-5): from the top of the screen to its bottom round one side is half a turn, and there's no end stop; within 8 of the GBA's pixels of the centre the finger's direction isn't read. Let go, the dial stays where it's left; a tap (lifted within half a second, moved less than 4 pixels) within 34 pixels of the centre puts it upright at once. The game is given the dial's angle at once, every frame (a tilt sensor reads where the console is, not how fast it turns, so nothing chases it). The stick does nothing in Touch mode.

**YTT-5. What the game is given.** The cartridge's sensor reads the pull of gravity along the screen's two axes, in counts of its sample (level at 0x3A0 on each). For the console at an angle θ the game reads 0x3A0 + 110 sin θ across and 0x3A0 + 110 cos θ down (110 counts standing for the earth's pull: the game's own calibration takes whatever it's given, so the player's "stand straight" sets how far a tilt goes); the flick (L and R together) makes the downward reading −110 for its 4 frames. Only the game being played is given anything: hidden copies (the logo's) read 0x3A0 on both.

**YTT-6. The Touch button.** In Tilt mode the second screen has a **Touch** button along the top of the picture, where the contextual toggle's button goes (left, centre or right by the toggle_button setting; left when that's off), in that button's look but larger, partly see-through. A tap on it, or the contextual toggle's hotkey (**HOME + A**, `hotkey_toggle`), goes to Touch mode; the hotkey works whether the Contextual toggle setting is on or off, in this game; it does nothing with the second screen off or with one screen.

**YTT-7. The Tilt and Menu buttons.** In Touch mode the **Tilt** button is where the Touch button was; a tap on it or the hotkey goes back to Tilt mode, the console level at once (the stick's from the next frame). The **Menu** button, in the top corner opposite, opens the pause menu, since a tap on the picture is the dial's (the hotkey and the swipe up from the bottom edge work as ever).

**YTT-8. Exceptions.** This game is an exception to the Philosophy page's rules, as WarioWare: Twisted! is (WWT-10), the owner's model for it: the game can't be played without tilting something, and the RG DS Plus can't be tilted while it's open.
- **No in-game touch (5):** in Touch mode the touchscreen sends the game the console's angle.
- **Nothing on the second screen to act on (2), only the game's own graphics (4):** the Touch, Tilt and Menu buttons are GBA DS's own, and the logo is drawn turned.
- **A GBA with two non-touch screens (1):** the second screen is a dial in Touch mode.

## Exceptions

YTT-8 (as WarioWare: Twisted!'s WWT-10): the dial and the buttons on the second screen, the turned logo, and the left stick standing in for turning the console.

## Addresses

- **The tilt sensor:** mGBA's GBA tilt hardware (0x0E008000 = 0x55, 0x0E008100 = 0xAA asks for a sample; 0x0E008200 / 0x0E008300 X low and high, 0x0E008400 / 0x0E008500 Y), read as 0x3A0 minus (the rotation source's value >> 22); `emu_set_tilt` gives it the counts (YTT-5). Read by the game every frame (0x3A0 level, 0x404 with x = 100: checked in the harness).
- **The calibration** (every start): Caution, how to hold it, Step One (right), "tilt until Yoshi stands straight, then press A", Step Two (left), the same, then a ball rolling ("is the ball moving the way you want?" Yes / No, No calibrating again). With a level sensor it's taken as it is and the game goes on.
- **The title:** DISPCNT 0x1640: BG1 the lettering, BG2 the scenery, sprites the cherries, PRESS START and the copyright.
- **In a level** (1-1, reached from a new game: A through the story, about 135 presses): Yoshi slides and leans with the tilt; the scenery turns where the level turns (not on 1-1's flat start).

## Not covered yet

- **The device's own motion sensor** (Tilt mode from turning the device): not read; WarioWare: Twisted!'s gyro wasn't found on BananaOS either. The stick stands in.
- **What the flick (L and R together) does in play:** sent (YTT-5), not seen to do anything on 1-1's start; the GameShark saves (USA and Europe) would reach later chapters to look.
- **Later chapters, bosses, the challenge modes and the ending:** the logo, as everywhere (YTT-2); not looked at one by one.
- **The sensitivity:** 35 degrees for the stick all the way and 110 counts for the earth's pull are first guesses, to be tuned on the device.
- **The RetroArch core:** gives the cartridge level (as for Game Boy tilt cartridges).

## For the merge

Changelog line: "**Yoshi Topsy-Turvy** (Yoshi's Universal Gravitation, Yoshi no Banyuuinryoku): tilt with L and R or the left stick (both together flick it), or switch the second screen to Touch mode and turn the game by dragging round it, as in WarioWare: Twisted!; the logo on the second screen turns with the game."

Wiki section (`wiki/Supported-games.md`):

### Yoshi Topsy-Turvy

The cartridge feels how you tilt the Game Boy Advance, so GBA DS gives you two ways to tilt it, as it does for WarioWare: Twisted!. In **Tilt mode** (how the game starts) L and R tilt it left and right while you steer Yoshi with the D-pad (the left stick works too), and L and R together give it a quick flick. Tap **Touch** on the second screen (or press HOME + A) for **Touch mode**: drag your finger round the second screen to turn it, and tap the middle to put it level again; **Tilt** goes back, and **Menu** opens the pause menu. The game's logo on the second screen turns as you tilt. Calibrate as the game asks at each start: tilt until Yoshi stands straight, then press A. Works in the USA, European and Japanese releases.
