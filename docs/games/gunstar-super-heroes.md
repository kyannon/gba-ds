# Gunstar Super Heroes (Gunstar Future Heroes in Europe)

| | |
|---|---|
| Releases | `BHGE` Gunstar Super Heroes (USA) · `BGXJ` Gunstar Super Heroes (Japan) · `BHGP` Gunstar Future Heroes (Europe): the same screens and registers; Japan has its own code |
| Dumps | `BHGE` cartridge `7cd86b02` (tested) · `BGXJ` cartridge `6d4307f7` (tested) · `BHGP` cartridge `8c541d13` (tested) |
| Mods | `BHGE` Gunstar Super Heroes (Full screen) v1.0 `cf7fb159` (tested) · `BHGP` Gunstar Future Heroes (Full screen) v1.0 `2032f71e` (tested) · `BGXJ` Gunstar Super Heroes (Full screen) v1.0 `74ef2ad3` (tested) |
| Profile | `src/profiles.c`: the `GSH_PROFILE` entries, one per release for its title's timing (`gsh_compose`) |
| Tests | `tests/regress/gunstar-super-heroes.json` (`tools/regress.py gunstar-super-heroes`) |
| Toggle | `none`: one picture |
| Status | supported since v1.9.5 (merged Dec 19, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list gunstar-super-heroes`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The game is a run-and-gun: its HUD is a bar along the top of the screen (the player's health, the three weapon slots with their icons and the bar between them, the score). The HUD is what moves to the second screen, so the stage gets the whole game screen (the owner's request, Dec 16, 2026). Behind the HUD there is nothing the game would show, so it sits on the pause screen's own blue, the screen the game shows the same HUD over when paused, with the logo in the blue under it.

## Rules

**GSH-1. Logo.** The logo is the title's GUNSTAR SUPER HEROES plaque (GUNSTAR FUTURE HEROES in Europe), BG2, taken as it turns to face the player, as good as square (its top as wide as its bottom, the owner's request, Dec 16, 2026: 182 frames after the last START past the opening, 180 in Japan, one past square, where its ™ is whole; its sides, a pixel or two off, trimmed straight), without the burning stage round it.

**GSH-2. In a stage: the HUD off the game screen, always on the second.** All through a stage, in each of its areas (the first stage's second and third areas too: the owner's note, Dec 17, 2026), the HUD's top 15 rows (BG0: health, the weapon slots and their bar, the score; with the weapons' icons in the slots' rings, sprites; nothing else drawn up there goes with it: a boss's shots and explosions passing those rows stay on the game screen, the owner's bug report, Dec 19, 2026) leave the game screen and go to the second screen, where the game draws them, at the top. The rest of BG0, the stage's far background, stays on the game screen. Where the game takes its HUD away (a conversation, the pause's fades, the black between a stage's areas) the second screen keeps the HUD as it last was, so it never leaves the second screen or comes back onto the game screen (the owner's request, Dec 18, 2026: it flickered back). *An exception (the owner's request, Dec 18, 2026):* on the game screen the HUD's rows are black (16 of them: the HUD's navy bottom row too, where the game doesn't draw its scenery over it; the owner's note, Dec 18, 2026, saw it under the bar), over everything the game would draw there: on the GBA the HUD covered them, and what the game keeps there is the rows it fills as its camera goes, often garbage (girders, the far scenery's wrong rows; earlier tries drew the scenery up to the top, Dec 17, and left the garbage out of it, Dec 18). The moments they aren't black are a conversation, whose text box is drawn there, and the pause screen, which is whole on the game screen, its own HUD along its top (until v1.9.6 the black strip covered that too).

**GSH-3. Behind the HUD: the pause screen's blue and the logo.** *An exception (the owner's request, Dec 16, 2026).* The second screen behind the HUD is the pause screen's own background, taken on the hidden copy: its blue, the PAUSE and menu bars painted over in the blue itself, the lines along its bottom kept; and in the blue between the HUD and those lines, the logo, centred, made smaller if it doesn't fit there. The HUD is live over it.

**GSH-4. Off a stage: the logo.** From power-on (the licence screen, the SEGA and Treasure logos, the intro: the owner's bug report, Dec 19, 2026, the HUD's bar and picture came up over them), on the title and its menus, the stage cards, the saving screen and the story's scenes (outside a stage), and from the end of a stage, a quit or a game over, the second screen shows the logo. Not between a stage's areas: the game is outside a stage there for half a second or so too, but that comes straight after the screen fading out for the next area, and the HUD is held through it (the owner's note, Dec 18, 2026: the logo came up for a few seconds there). Inside a stage, a conversation keeps the HUD held there (GSH-2; its GUNSTAR SUPER HEROES banner along the bottom stays on the game screen: the owner's bug report, Dec 18, 2026); a conversation's state loaded on its own has no HUD to hold yet, so the logo.

**GSH-5. Paused: the pause screen's blue.** From the moment the player presses START in a stage, as the game screen fades into the pause screen, the HUD and the logo on the second screen fade into the blue behind the pause screen's menu, and the second screen stays that blue, plain, while the pause screen is open (which has the HUD too); they come back as the stage does, in one fade from the blue as the game screen comes up from black (the owner's report, Dec 25, 2026: they came up while it was still black, went dark and came up again) (until v1.9.6 the second screen faded to black; the owner's request, Dec 25, 2026). A state saved paused comes up blue.

**GSH-6. With the full screen patch: the game screen whole (the owner, Dec 30, 2026; GEN-42).** With the full screen patch on, the stage's picture fills all 160 rows of the game screen: no black rows, and no health, weapons or score there. The second screen is the same as without the patch, in a stage, a conversation, the pause and between areas (GSH-2 to GSH-5): the HUD along its top, with the weapons' icons in their rings. One thing is better: the icon doesn't go for two frames as the player takes another weapon, because its flash is shown too. The pause screen and conversations are the game's own, whole on the game screen, as without the patch. (Cases `gsh-*-patch-fullscreen`.)

## Addresses


The game's mode byte, `0x020291B0` (USA and Europe; Japan `0x020291A0`): `6` playing a stage, `7` the pause screen coming up (the game fading out), `8` open, `9` closing, `5` play coming back, `4` between a stage's areas, `10` the screen fading out for the next area (then `0` for half a second or so, then `1` to `5`), `0` the title, the stage select and the story's scenes. The byte means that only in a stage: outside one the game counts down from 255 in it (through the opening's logos and the intro, a frame at a time), so a stage is told first by the game's scene, the handler it calls each frame, a pointer 8 bytes before the mode (`0x020291A8`, Japan `0x02029198`): `0x0800742D` in every stage (Japan `0x08007431`, Europe the same as the USA), `0x0807xxxx` for the opening, the title, the menus, the saving screen and the story, and for one frame between scenes a loader (`0x08001205`, taken as the scene before it). Checked by playing all four moons' stages (the shooter, the jungle and its boss, the tower's two areas, the caves and the train, the casino board). A conversation inside a stage keeps `6`; it's told by the sprite window on (DISPCNT `0x8000`) with the conversation's own layers (its text on BG1, BG1CNT `0x5C08`; the text box on BG2, `0x5609`; the GUNSTAR SUPER HEROES banner on BG0, `0x180B`), or the text box's flag (`0x02002793` 1: seen at one moment of a conversation and 0 at another, the owner's bug report, Dec 18, 2026, where the bar covered the text) with the text box's layer (BG2CNT `0x5609`): in the third moon's caves the flag is 1 in play for seconds at a time, with the sprite window on and no text box (found playing the stages, Dec 19, 2026). The sprite window alone isn't enough: some rooms have it on in play (the owner's bug report, Dec 18, 2026: a hall where the HUD came back onto the game screen). Found in the USA release; Europe and Japan are taken to keep the text box's flag at the same address (0 in their play; no conversation of theirs tried). Found by comparing play, pause and the other screens in the first stage's three areas; BG0CNT, used before, changes from area to area (`0x1B03`, `0x1B08`, `0x9802` in the first stage), while BG0 is always the HUD's layer (and the pause screen's). The weapons' icons are sprites from tile 896, priority 0, at x 48-104 in the top 12 rows (the selected one 16x16, the others 8x8 scaled); a boss's shots and explosions up there are from tile 600 to 880, the boss's top from tile 384. The pause screen's blue is painted from row 15 to row 141; the lines along its bottom are from row 142.

With the full screen patch the HUD isn't on the game's picture any more, so it's drawn from what the game still keeps of it (the patch's marker says where: docs/FULLSCREEN.md): its BG0CNT at `0x030062BC` (Japan `0x03005F3C`), its sprites as they go to OAM in one of two lists from `0x020277D0`, `0x800` apart, the halfword `0x02028D0C` (Japan `0x02028CFC`) saying which. Its own sprites are always at the same places: the weapon in use 16x16 at x 56, 72 or 88, y 0, the others 8x8 at x 60, 76 or 92, y 4.

## Not covered yet

- The full screen patch on the 3DS (its core has no HUD from memory yet).
- Stages past the first: all four moons were played in the USA release with the game's cheats (Dec 19, 2026): the shooter, the jungle and its boss, the tower's first two areas, the caves and the train, the start of the casino board. Not reached: the moons' later areas and bosses past those, the casino's dice games, the final stages; Europe and Japan only in their first stage.
- Europe's HUD has its own layout (a heart for PLAYER): only the first stage is tried.

## How the states were made

All from power-on in the harness, START every 100 frames (Europe: English first) into the first stage, RIGHT held a second: `stage1`, then START: `paused`. In the USA also `title` (the plaque settled), `stage-select` (EARTH's card) and `story` (the scene before the stage), and from `stage1`, LEFT and B held 40 frames at a time: `area2` (after 30 of them, the second area's orb room) and `area3` (after 50, the factory).

## For the merge

**Merge this before v2.0 is released.** The patch is already on `gba-patches`' `main`, so v2.0 offers it. Without this branch, v2.0 would still draw the black strip, and the weapon icons would be missing.

CHANGELOG.md (What's new):

- **Gunstar Super Heroes: a full screen patch** (Gunstar Future Heroes in Europe). The game never drew the picture behind its health bar, so the game screen had a black strip along its top. The patch draws the missing part. The health bar, score and weapons stay on the second screen. When you play an original copy of the game, Patches says "Patch available!" in the pause menu and downloads it for you. Not on the New Nintendo 3DS yet.

wiki/Supported-games.md, at the end of the game's section:

> **Full screen patch:** Patches in the pause menu offers a patch that fills the whole game screen, with no black bar along the top. The second screen stays the same. The patch doesn't work on the New Nintendo 3DS yet.
