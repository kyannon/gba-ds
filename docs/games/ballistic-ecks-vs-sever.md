# Ballistic: Ecks vs. Sever

| | |
|---|---|
| Releases | `AEEE` USA · `AEEP` Europe (Ecks vs. Sever II: Ballistic; English, French, German, Spanish, Italian) |
| Dumps | `AEEE` cartridge `0477f153` (tested) · `AEEP` cartridge `83297d13` (tested) |
| Profile | `src/profiles.c`: the `AEEE` entry; `AEEP` is a variant of it (`bes_eur`: its title); what it needs is in `src/ballistic.inc` |
| Tests | `tests/regress/ballistic-ecks-vs-sever.json` (`tools/regress.py ballistic-ecks-vs-sever`) |
| Toggle | `none`: one picture, the Objectives page (GEN-14) |
| Status | new, on its branch `game/ballistic-ecks-vs-sever`: tried on the device twice (Dec 28, 2026); the second screen flashes with a hit since then, not tried there yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list ballistic-ecks-vs-sever`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

The second Ecks vs. Sever game keeps a mission's objectives on a page of START's menu. That page has room under its text for the HUD, so both go to the second screen, as in [Everything or Nothing](007-everything-or-nothing.md): what to do, and what you have to do it with.

- **The page is the game's own (Philosophy 4)**, but without the little globe that turns in its corner: in a picture taken every few seconds it would stand still and jump (Philosophy 2, nothing that makes you look twice).
- **What you aim with stays (Philosophy 2).** The crosshair, the scope, the weapon and the messages stay on the game screen.

## Rules

**BES-1. Logo.** The logo is the title's plate of lettering, cut straight along its edges: BALLISTIC over ECKS VS. SEVER in the USA, ECKS VS. SEVER II over BALLISTIC in Europe.

**BES-2. In a mission: the Objectives page.** While you play, the second screen shows START's Objectives page without its globe, taken again about every three seconds.

**BES-3. The HUD on it.** The health dial, the ammunition and the clips leave the game screen and are along the page's bottom: the dial at the left, one and a half times its size, the ammunition and the clips at the right, twice theirs. The red ! that comes up beside the dial goes with it. A weapon with no ammunition (the knife) has only the dial. The hand at the top of the game screen stays there: it says that you can act on what's in front of you, like a message. The scope changes nothing there.

**BES-4. Paused: all of it stays.** While START's menu or one of its pages is open, your own Objectives too, the second screen stays as it is, through the black before and after the menu.

**BES-5. Everywhere else: the logo.** The title, the menus, the briefings, a mission's end and the menu after EXIT GAME show the logo.

**BES-6. Two-stick controls.** With **FPS** under Controls (GEN-36): the left stick walks and sidesteps; the right stick turns; R1 fires; the bottom and left buttons act (doors, switches; the game changes weapon with the same button when there's nothing to act on); the top button takes the next weapon; the right button crouches or dives; L1 and SELECT aim. Aiming, the right stick moves the sight, up and down too, and the left stick zooms (up is closer). It works with each of the game's three control sets (A, B and C).

**BES-7. A hit: the whole second screen flashes.** When you're shot, the game turns its HUD white and lets it fade back over half a second. The whole second screen goes white and back with it.

## Addresses

The same in both releases, but for `BES_IDLE`.

- `0x02004E00` (32 bits): 5 playing, 7 paused, `0x0B` a mission complete, `0x14` the front end, and for two frames on the way into START's menu.
- `0x02000440`: a function's address: `0x08041A58` (USA) or `0x08041C00` (Europe) in a mission, another in the front end; tells those two `0x14`s apart.
- `0x0200471C`: the player (a pointer; it stays after a mission); its byte at +0x1F, bit 1: aiming.
- `0x02001E54` (a halfword): the control set: 0 or 1 A, 2 B, 4 C.
- The HUD is sprites of priority 0 with their tops in rows 2 to 4, and the ! (8x16) at 36,10; the hand (top centre) is a prompt and stays; the crosshair is at row 72, the weapon priority 1.
- `0x05000208`: a black of the HUD's palette, on its way from white to black after a hit (BES-7).
- On its way to START's menu the game turns every colour black while it still counts as playing (about five frames): the HUD's picture is held from there (`BES_V_HELD`).

## Not covered yet

- **A mission with many objectives.** The page writes them in its middle; with five or more, the first or last could reach the heading or the HUD. Only the first mission's page was seen.
- **Missions after the first, and a mission's end** weren't reached in the emulator.
- **Multiplayer.** Not looked at.

## For the merge

- **Changelog (New games):** **Ballistic: Ecks vs. Sever**: the mission's objectives on the second screen, with your health, ammunition and clips. With two analog sticks, pick **FPS** controls: left stick to move, right stick to turn, R1 to fire.
- **Wiki, Supported games:** Ballistic: Ecks vs. Sever (USA; Europe, as Ecks vs. Sever II: Ballistic). In a mission: the Objectives page, with health, ammunition and clips. Controls: GBA or FPS (two sticks).
- **Philosophy, exceptions:** the HUD at one and a half and two times its size; the two-stick controls (GEN-36), in the exceptions list beside the four-button and SNES layouts (written on the shared branch).
