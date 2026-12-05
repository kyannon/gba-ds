# Custom Robo GX

| | |
|---|---|
| Releases | `ARJJ` Japan only, also played in English with a fan translation (two of them, mods of it) |
| Dumps | `ARJJ` cartridge `f533dc13` (tested) |
| Mods | `ARJJ` Full English v1.0.1 `8a05689d` (tested), English translation v0.3 `cb480e39` (tested) |
| Profile | `src/profiles.c`: the `ARJJ` entry (`crgx_compose`, `crgx_virt`) |
| Tests | `tests/regress/custom-robo-gx.json` (`tools/regress.py custom-robo-gx`) |
| Toggle | `none`: one picture, the battle's arena map (CRGX-4) · GEN-14 |
| Status | in progress (branch `game/custom-robo-gx`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list custom-robo-gx`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Asked what the game would have put on a second GBA screen: Custom Robo GX is a story told in menus and still scenes (rooms, the town and island maps, shops, the Customize screen), and robo battles in a holosseum, a walled arena seen from behind the player's robo. In a battle the player can't see the whole arena, and the game has a screen that shows it: **Holosseum info**, one of the five choices of the menu before every battle (Customize, Opponent info, Holosseum info, Advice, Start battle), the arena drawn from above in its frame with its name and a line about it.

- **In a battle: the arena from above (Philosophy, 1 and 2).** The owner asked for the pre-battle map during battles (Dec 5, 2026). It's the game's own screen, opened on the hidden copy while the pre-battle menu is up and kept through the battle that follows, as Breath of Fire keeps its party overview through its battles. The arena doesn't change during a battle, so the picture taken before it stays true.
- **Everywhere else: the logo (Philosophy, 2 and 3).** The menus, scenes and maps are the game's whole screen and need nothing beside them; the owner asked only for battles.
- **The game's own screen, whole (Philosophy, 4).** Holosseum info is taken as the game draws it: the two title boxes, the arena in its stone frame, the description box, the backdrop. It has no cursor or prompt to leave out.
- **Where the robos are: not yet.** The map has no markers of its own; the owner's idea of showing the players on it needs an exception (Philosophy, 3 and 4), asked about on Dec 5, 2026 (see "Not covered yet").

## Rules

**CRGX-1. Logo.** The logo is the title's lettering, BG0 above row 118: カスタムロボ GX with its cube and ジー・エックス (Japan, and the v0.3 translation, which keeps it), CUSTOM ROBO GX with its cube (the Full English v1.0.1 translation, its own title: GEN-20), without PUSH START (sprites) and the copyright line.

**CRGX-2. The logo outside battles.** From power-on through the opening, the title, the file and main menus, the scenario (rooms, conversations, Makano City's and Masters Isle's maps, shops, the parts screens), the pre-battle menu and its screens (Customize, Opponent info, Holosseum info, Advice), the "BATTLE!" banner, the results and VS Battle's link screens, the second screen shows the logo. Told by the display: a battle is the only place the game uses display mode 1 with BG2 on (the title uses mode 1 without BG2, the opening mode 2, everything else mode 0).

**CRGX-3. The arena map taken before a battle.** While the pre-battle menu is up (the screen dimmed under its five choices) or the game's own Holosseum info is open, the hidden copy opens Holosseum info (the menu's third choice, the cursor moved there with Up / Down, then A) and takes its whole screen once it has held still. Taken again at every refresh and at once when the game's screen changes (the scene the game runs, its pointer at 0x02000068).

**CRGX-4. Battles: the arena map.** In a battle, from the cubes dropping into the arena, through the countdown and the fight, to the win or lose banner, the second screen shows the last Holosseum info taken (CRGX-3), whole, at its own size (GEN-5). Back on the results, the logo again (CRGX-2).

**CRGX-5. Forgotten after a battle.** When a battle ends (the display leaves mode 1), the map taken for it is forgotten, so a battle no Holosseum info was taken for (one loaded from a state saved by another emulator or before this rule, or a battle with no pre-battle menu before it) shows the logo, not another arena. A state GBA DS saved in a battle keeps its map (GEN-7).

**CRGX-6. The game screen.** Nothing leaves the game screen: the HP bars, the timer and everything in the arena stay as the game draws them.

**CRGX-7. The English translations.** On the Full English translation v1.0.1 (a BPS) and the English translation v0.3 (an IPS), each as a patched ROM or its patch on the Japanese ROM (GEN-9), CRGX-1 to CRGX-6 hold as they are: the same addresses and screens, Holosseum info in English ("Holosseum" / "Basic Stage A" on v1.0.1, "Holoseum" / "BasicStg A" on v0.3, whose description box stays in Japanese). Names from a save made on the Japanese game show as the translations' own odd characters (their fonts have no kana).

## Addresses

The scene the game runs: a pointer at 0x02000068 (the pre-battle menu and the battle's start 0x082C6DFC, the fight 0x080C277C, the win or lose banner 0x082C8C9C, the Ultimate Fort's desk and results 0x082BB240, the player's room 0x082C1580, the maps 0x082C58B4, the main menu 0x08045108): used only as a key that changes (CRGX-3), never compared to a value. The pre-battle menu's cursor is the byte at 0x0200FCB8 (0 Customize to 4 Start battle) and its last index the byte at 0x0200FCBC (4 there; 3 and 2 in the Ultimate Fort's menus; left as they were when a menu closes). Display: a battle 0x1741 (mode 1, BG0-BG2 and sprites), the title 0x1141, the opening 0x1042 / 0x1C42 / 0x1842, everything else 0x1340 or 0x1740 (mode 0). The robos' battle records are 0x7F0 bytes apart from 0x02038C00 (the player's first): HP a halfword at +0x34 (600 for the robos tried). The battery save is a 64 Kbit EEPROM; the owner's `.sps` comes out of `tools/sharkport.py` in the game's order and needs each 8-byte block reversed for mGBA.

## Not covered yet

- **Markers for the robos on the map** (the owner's idea, Dec 5, 2026): waiting for the owner's answer on the exception (the YOU and ENEMY lettering of the HP bars as the markers, moved to each robo's spot by its position in its battle record).
- **Other holosseums.** Every battle reached so far (No-Limit Battle levels 1 and 2 at the Ultimate Fort, rounds 1 and 2) is in Basic Stage A; another arena's Holosseum info is the same screen with another picture.
- **Scenario battles.** The story's own battles haven't been reached with the owner's save (it is far into the story, at Masters Isle); if one has no pre-battle menu, it shows the logo (CRGX-5).
- **VS Battle** needs a second cartridge over the link cable: its waiting screen is mode 0 (the logo); a linked battle hasn't been tried.

## How the states were made

From the owner's save (`saves/ARJJ-gameshark-10750.sav` in the fixtures, from their `.sps`: Masters Isle, 9:58 played), in the harness: the title, Continue, file 2, Scenario Mode, out of the house, Makano City's map to Masters Isle, the Ultimate Fort, No-Limit Battle Level 1, its pre-battle menu, Holosseum info, Start battle; the same steps on both translations. A round 2 was reached by setting the opponent's HP (0x02039424) to 0 in the first fight (a poke: the win banner and results that follow are the game's own).

## For the merge

- Changelog (New games): **Custom Robo GX** (Japan, and its Full English v1.0.1 and v0.3 translations): in a battle, the second screen shows the arena from above, the game's own Holosseum info screen, taken in the menu before the battle; the logo everywhere else.
- Wiki, `wiki/Supported-games.md`: a table row (Custom Robo GX, Japan, romhacks tested: Full English v1.0.1, English v0.3) and the section:

  ### Custom Robo GX

  In a battle, the second screen shows the whole holosseum from above, as the game's Holosseum info screen draws it. It's taken from the menu before each battle, so it isn't there for a battle loaded from a save state made somewhere else; then the logo shows. Everywhere else (the story's scenes, maps, menus and shops) the second screen shows the logo. Played in English with the Full English v1.0.1 or v0.3 translation, it's the same.
