# River City Ransom EX

| | |
|---|---|
| Releases | `BDTE` USA · `BDTJ` Japan (Downtown Nekketsu Monogatari EX) |
| Dumps | `BDTE` cartridge `8686436e` (tested) · `BDTJ` cartridge `32e9a0bd` (tested) |
| Profile | `src/profiles.c`: the `BDTE` entry (with `BDTJ`) |
| Tests | `tests/regress/river-city-ransom-ex.json` (`tools/regress.py river-city-ransom-ex`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list river-city-ransom-ex`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**RCR-1. Logo.** The logo is the title card's lettering (River City Ransom EX, the S in RANSOM solid black as on the title; in Japan Downtown Nekketsu Monogatari EX, cut out of the red panel behind it, with its black outline: the panel is background, the owner's decision, Dec 25, 2026), without the copyright lines under it. The title card comes after a story's opening conversation (skipped with START). Its edge is cut and touched up by hand (`tools/logo_art.py`; the owner's notes, Dec 25 and 26, 2026): in the USA, the cards and letters have soft edges, and the inside of the a is solid.

**RCR-2. Status screen.** While a story is being played (on the street, not at the Story / Manage Data menu or the title card), the second screen shows the Status screen (pause, Status), opened on the hidden copy and kept up to date about once a second: the character's stats, on solid blue, without the street behind it. Along its top is the bar with the name, stamina and money, live: it changes at the same moment as the game's, on the street, in shops and in the pause menu's screens (until Dec 26, 2026 it was as old as the last Status picture, so in a shop the money didn't go down as you bought). The stats themselves are taken again once you're back on the street. Its message box along the bottom (the "status" line and OK / Name) is left black, without its text (as for other games' prompts).

**RCR-3. No HUD on the game screen.** While a story is being played, and in the pause menu and its screens, the bar along the top of the game screen (name, stamina bar, money) leaves the game screen for the second one (RCR-2): the street shows there instead. The message box along the bottom stays.

**RCR-4. Logo elsewhere.** The second screen shows the logo before the first Status picture (through a story's opening conversation, where START skips the conversation instead of pausing) through the ending (its words over black and the photo), and again back at the title card or the Story / Manage Data menu.

**RCR-5. One screen.** With `layout = single` the top bar stays where the game draws it.

**RCR-6. Fades on both screens.** Whenever the game screen fades to black or up from it (walking into another street, a building, the title card, a story's opening and its end), the whole second screen does too, step for step at the same moment: the Status with its bar, or the logo. It's black for as long as the game screen is, and comes up with the new place (the owner's rule, Dec 26, 2026; until then the Status stayed lit). From power-on or a restart too: black with the game screen before the ATLUS logo, and black after it until the title's menu fades in (the owner's report, Dec 26, 2026: the logo lit up halfway and went out again there, the game running a fade on an empty screen). A pause menu's or a shop's blue tint isn't a fade: the second screen stays as it is there.

## Exceptions

- The Status screen's background is a plain blue (one of the colours the game tints the street with behind its pause screens) instead of the tinted street: the owner's choice, so the stats read cleanly.

## Not covered yet

- Restaurants, two players and the game over screen are untried: the top bar leaves the game screen through every pause screen and while on the street, judged by the game's screen number (5 to 15). A whole story with its shops, bosses and ending was played through with a recorded run of the USA release (Dec 26, 2026).
- The Japanese release has a logo test only; its RAM and menus look the same as the USA release's (checked on one state).
