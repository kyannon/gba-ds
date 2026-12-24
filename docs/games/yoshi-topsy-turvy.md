# Yoshi Topsy-Turvy (Yoshi's Universal Gravitation in Europe, Yoshi no Banyuuinryoku in Japan)

| | |
|---|---|
| Releases | `KYGE` USA · `KYGP` Europe (English, German, French, Spanish, Italian; a language list at power-on) · `KYGJ` Japan |
| Dumps | `KYGE` cartridge `e64c265c` (tested) · `KYGP` cartridge `05f4d0aa` (tested) · `KYGJ` cartridge `31594b7a` (tested) |
| Profile | `src/profiles.c`: the `KYGE` entry (logo-only, `tiltDial`: the tilt and the dial, in `src/ww_twisted.inc` with WarioWare: Twisted!'s); `KYGP` and `KYGJ` are variants of it (`yt_eur`, `yt_jpn`: their steps to the title). `emu.c` gives a GBA tilt cartridge its reading (`emu_set_tilt`) |
| Tests | `tests/regress/yoshi-topsy-turvy.json` (`tools/regress.py yoshi-topsy-turvy`) |
| Toggle | `none`: the second screen has no pages or views to turn (the hotkey does nothing in this game: no Touch mode, YTT-3) · GEN-14 |
| Status | on its branch, `game/yoshi-topsy-turvy` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list yoshi-topsy-turvy`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules), except where the exceptions below say otherwise.

Yoshi Topsy-Turvy is played by tilting the console: its cartridge has a tilt sensor that feels which way gravity pulls, and turning the GBA like a steering wheel turns Yoshi's world (and every start begins by calibrating it: "tilt until Yoshi stands straight, then press A", once to the right, once to the left). Like WarioWare: Twisted! ([its rules](warioware-twisted.md)), the owner's model for it, its second screen has a job of its own: **L and R tilt the console** (both together flick it), so the D-pad can steer Yoshi meanwhile, or the device's own accelerometer where it has one. In a level the second screen shows the game's HUD and its sky, Yoshi turned with the console, and "Press L and R to tilt!"; elsewhere the logo, turned.

## Rules

**YTT-1. Logo.** The logo is the title's lettering (BG1 alone): in the USA YOSHI with its egg and Topsy-Turvy, in Europe YOSHI'S with its egg and Universal Gravitation, in Japan ヨッシーの万有引力 with Yoshi's Universal Gravitation under it, each with its ™; without the scenery, the cherries, PRESS START or the copyright line. It's taken past the tilt sensor's calibration (A through every screen; the sensor taken as it is): USA at frame ~2400 (11 presses), Europe ~2800 (12: its language list, English first, and a health warning first), Japan ~2600 (10).

**YTT-2. The second screen.** In a level, the second screen is drawn from the game's own pictures (the owner's design, Dec 21), the game screen untouched but for its HUD (YTT-9): the level's sky (BG1) at half strength behind and Yoshi's own sprite, both taken once as the level comes up (and again after a state is loaded) and kept as they are, so nothing the game puts up later, such as its "Give It a Try" boxes, comes through (the owner's note, Dec 22); the HUD bar along the bottom (BG3 from row 128 down, where the boxes never are: the coin count) with its apples, live, where the game has them; Yoshi's sprite in the middle, half as large again, turned about its centre to the angle the game is given (clockwise as the console turns right, YTT-5); and "Press L and R to tilt!" along the top, centred, white with a black outline in GBA DS's pixel font. A level is told by its layers (BG0, BG1, BG3 and sprites on, BG3's settings the HUD's) and Yoshi's 256-colour 64 x 64 sprite. After a page turn to a new stage (its header changes) the sky and Yoshi are taken again from it. The bar on the second screen is held as it last was while the game has it mostly cleared (in the turn). A moment between a level's screens that fails that test for up to 20 frames keeps the level's picture, and the HUD off the game screen (YTT-9), as they were (the owner's note, Dec 23: a one-frame logo flash). Elsewhere (the calibration, the title, the menus, the story) it is the logo at full strength on white, centred, turned to that angle.

**YTT-3. Tilting: L and R, or the device.** The console is tilted only by **L** and **R** (the game reads neither: the owner's choice, Dec 21, so the D-pad steers Yoshi meanwhile) and by the device's own accelerometer where it has one (SDL's, else a Linux IIO device's; read from how the device was held when the game started, which is level; GBADS_TILT_INVERT=1 turns its direction round; not tried on a device that has one). L and R turn it left and right while held, about the axis through its screen: from level to 35 degrees in a sixth of a second (10 frames), back to level as fast when let go, so a short press is a small turn; with the accelerometer, the two are added. **L and R together** flick it: the top edge lifted hard for 4 frames, then back. Every start and state load is level. The left stick doesn't tilt: it's the D-pad, as in any game. There is no Touch mode: a touch on the second screen is as in any game (a tap opens the pause menu).

**YTT-4. (Retired Dec 21: Touch mode and its dial, the owner's choice.)**

**YTT-5. What the game is given.** The cartridge's sensor reads the pull of gravity along the screen's two axes, in counts of its sample (level at 0x3A0 on each). For the console at an angle θ the game reads 0x3A0 + 110 sin θ across and 0x3A0 + 110 cos θ down (110 counts standing for the earth's pull: the game's own calibration takes whatever it's given, so the player's "stand straight" sets how far a tilt goes); the flick (L and R together) makes the downward reading −110 for its 4 frames. Only the game being played is given anything: hidden copies (the logo's) read 0x3A0 on both.

**YTT-6. (Retired Dec 21: the Touch button.)**

**YTT-7. (Retired Dec 21: the Tilt and Menu buttons.)**

**YTT-9. The HUD only on the second screen.** In a level (as YTT-2 tells one), the HUD bar along the bottom of the game screen (BG3 from row 128 down: the coin count) and its two apples (the 32x32 and 16x32 sprites in palette 3 at row 104; their tiles change from level to level, so one stayed in the owner's report of Dec 22) are taken off the game screen, as they're on the second screen; what the game draws behind them shows instead. The level ends 136 rows below the top of the screen when its camera is as low as it goes, so with the camera there the rows the bar covered, from row 136 down, are past the level's bottom and the game's playfield holds stale tiles in them; only the rows past the level's bottom (its height, from the level's header, less the camera's height), and only while that edge is on screen, show the level's own green fill instead (the owner's notes, Dec 22 and 23: when Yoshi jumps and the camera rises, the level's own rows show there, with nothing painted), in one colour of the level's own, the same for the whole level (the most common colour of the most common green BG0 tile on screen with no see-through pixel as the level starts, else of its most common such tile; none: the sky; flat since the owner's note of Dec 23: choosing a tile again as the screen changed flickered), the owner's ask, Dec 22. The fill goes only where the playfield would have shown (over the layers behind it, by the line's own pixels), never over sprites, the layers in front, or pure black: the page turn between a level's stages, drawn by the game into its layers with a sprite for the curl, keeps its curl and its black (the owner's reports of Dec 23; an earlier "none while a window is on" missed it, the turn uses none). The fill keeps to its palette entry, not its colour, so it fades with the level as the game fades its colours out at a level's end; and over a moment that fails the level test it's held (with the bar's taking off) only while BG3 is still the bar's and the level's layers are on, and never over a screen faded all the way to black: the screen after a level comes up with nothing of the bar's rows left over it (stray rows along the bottom, the owner's report of Dec 23). Each stage chooses its colour again (a stage is told by its header: size and camera reach). The bar's two apples are taken by their places, in any palette (each stage has its own: 3, then 4). BG3 stays on the game screen above row 128, so the game's boxes ("Give It a Try") are where they are; the sun in the top left corner stays too. Elsewhere, the game screen is the game's as it is (the owner's ask, Dec 22). Every release (the same tiles and rows; the level's header and camera are 0x10 further on in Europe's). Checked on a second level from the chapter select (40 x 72 tiles: the camera's lowest 440, the height less 136).

**YTT-8. Exceptions.** This game is an exception to the Philosophy page's rules, as WarioWare: Twisted! is (WWT-10): the game can't be played without tilting something, and the RG DS Plus can't be tilted while it's open. L and R stand in for tilting the console; the second screen's Yoshi is drawn turned and larger, and its line "Press L and R to tilt!" is GBA DS's own text (the owner's choice, Dec 21).
- **Nothing on the second screen that makes the player look twice (2):** a line of text telling the player to press L and R.
- **Only the game's own graphics (4):** that line is GBA DS's own text, and Yoshi and the logo are drawn turned (Yoshi larger).
- **The GBA screen (1), the untouched game:** in a level, the HUD is taken off the game screen (YTT-9), as it's on the second screen.

## Exceptions

YTT-8 (as WarioWare: Twisted!'s WWT-10): L and R standing in for turning the console, the turned logo and Yoshi, and the line "Press L and R to tilt!" on the second screen. YTT-9: the HUD taken off the game screen in a level.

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

Changelog line: "**Yoshi Topsy-Turvy** (Yoshi's Universal Gravitation, Yoshi no Banyuuinryoku): tilt with L and R (both together flick it) while you steer Yoshi with the D-pad, or with the device's accelerometer where it has one; in a level the second screen shows the game's HUD (taken off the game screen), its sky and Yoshi turning with you."

Wiki section (`wiki/Supported-games.md`):

### Yoshi Topsy-Turvy

The cartridge feels how you tilt the Game Boy Advance, so GBA DS lets you tilt it with **L and R**: hold one to lean the world that way, a short press for a small lean, while you steer Yoshi with the D-pad; press both together for a quick flick. On a device with an accelerometer, tilting the device works too. In a level the second screen shows the game's coin count and apples (taken off the game screen, so the level has all of it), its sky, and Yoshi turning as you tilt, with a reminder to press L and R; elsewhere the game's logo, turning. Calibrate as the game asks at each start: tilt until Yoshi stands straight, then press A. Works in the USA, European and Japanese releases.
