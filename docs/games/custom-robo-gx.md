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
- **Where the robos are: an exception (Philosophy, 3, 4 and 6).** The map has no markers of its own. The owner asked for the players on it (Dec 5, 2026, confirmed Dec 6): each robo is marked by the lettering the battle already shows beside its HP bar, YOU and ENEMY, moved to where it stands, as Mega Man Battle Network's maps mark MegaMan with his head and Baldur's Gate its player with the red X from its quick slots. Listed among the Philosophy page's exceptions (CRGX-8).

## Rules

**CRGX-1. Logo.** The logo is the title's lettering, BG0 above row 118: カスタムロボ GX with its cube and ジー・エックス (Japan, and the v0.3 translation, which keeps it), CUSTOM ROBO GX with its cube (the Full English v1.0.1 translation, its own title: GEN-20), without PUSH START (sprites) and the copyright line.

**CRGX-2. The logo outside battles.** From power-on through the opening, the title, the file and main menus, the scenario (rooms, conversations, Makano City's and Masters Isle's maps, shops, the parts screens), the pre-battle menu and its screens (Customize, Opponent info, Holosseum info, Advice), the "BATTLE!" banner, the results and VS Battle's link screens, the second screen shows the logo. Told by the display: a battle is the only place the game uses display mode 1 with BG2 on (the title uses mode 1 without BG2, the opening mode 2, everything else mode 0).

**CRGX-3. The arena map taken before a battle.** While the pre-battle menu is up or the game's own Holosseum info is open (in the Ultimate Fort's battles and the story's alike: told by the scene the game runs, the pre-battle one, and its step, the menu or Holosseum info), the hidden copy opens Holosseum info (the menu's third choice, the cursor moved there with Up / Down, then A), waits for the game to be on that step and for the screen to hold still, and takes its whole screen. Taken again at every refresh and at once when the game's scene changes.

**CRGX-4. Battles: the arena map.** In a battle, from the cubes dropping into the arena, through the countdown and the fight, to the win or lose banner, the second screen shows the last Holosseum info taken (CRGX-3), whole, at its own size (GEN-5). Back on the results, the logo again (CRGX-2).

**CRGX-5. Forgotten after a battle.** When a battle ends (the display leaves mode 1), the map taken for it is forgotten, so a battle no Holosseum info was taken for (one loaded from a state saved by another emulator or before this rule, or a battle with no pre-battle menu before it) shows the logo, not another arena. A state GBA DS saved in a battle keeps its map (GEN-7).

**CRGX-6. The game screen.** Nothing leaves the game screen: the HP bars, the timer and everything in the arena stay as the game draws them.

**CRGX-7. The English translations.** On the Full English translation v1.0.1 (a BPS) and the English translation v0.3 (an IPS), each as a patched ROM or its patch on the Japanese ROM (GEN-9), CRGX-1 to CRGX-6 and CRGX-8 hold as they are: the same addresses and screens, Holosseum info in English ("Holosseum" / "Basic Stage A" on v1.0.1, "Holoseum" / "BasicStg A" on v0.3, whose description box stays in Japanese). Names from a save made on the Japanese game show as the translations' own odd characters (their fonts have no kana).

**CRGX-8. Where the robos are (an exception).** In a fight with the arena map up (CRGX-4), the YOU lettering from the player's HP bar and the ENEMY lettering from the opponent's are drawn on the map where each robo stands, centred on it, moving as it moves (the opponent's first, so YOU stays on top where they meet); the lettering as the game draws it at that moment (its tiles and colours, read from the game's own HUD), without the sky behind it. Where each robo stands comes from its battle record (its floor position, not its height: a robo in the air is marked where it would land under it), placed on the picture by the arena's size, the same for every holosseum seen (Basic Stage A and Practice Stage: robos keep between 11.5 and 52.5 across and 11 and 48.8 deep, drawn between x 75 and 166 and y 27 and 116). Before the HUD is up (the cubes dropping) or with a robo outside the arena (a fall, a record not yet filled), that marker is left out; the map stays. With the map put back from a state GBA DS saved (GEN-7) and no Holosseum info taken since, the map shows without markers until the next one is taken.

## Addresses

The scene the game runs: a pointer at 0x02000068 (the pre-battle menu and the battle's start 0x082C6DFC, the same for the Ultimate Fort's battles, the story's and both translations; the fight 0x080C277C, the win or lose banner 0x082C8C9C, the Ultimate Fort's desk and results 0x082BB240, the player's room 0x082C1580, the maps 0x082C58B4, the main menu 0x08045108): the room key (CRGX-3), and with 0x082C6DFC the pre-battle scene. Its step, the byte at 0x0200CC80, shared by every scene (in the pre-battle scene: 0 the menu, 1 Holosseum info, 2 Customize, 40 and 20 the BATTLE! banner going; 88 through a battle, from the cubes to the win or lose banner, with 0x0200CC81 2). The pre-battle menu's cursor is the byte at 0x0200FCB8 (0 Customize to 4 Start battle) and its last index the byte at 0x0200FCBC (4 there; 3 and 2 in the Ultimate Fort's menus; left as they were when a menu closes). Display: a battle 0x1741 (mode 1, BG0-BG2 and sprites), the title 0x1141, the opening 0x1042 / 0x1C42 / 0x1842, everything else 0x1340 or 0x1740 (mode 0). The robos' battle records are 0x7F0 bytes apart from 0x02038C00 (the player's first): HP a halfword at +0x34 (600 for the robos tried); the robo's floor position at +0x68C (across) and +0x690 (deep), its height at +0x694, each 20.12 fixed point (4096 a unit); the copies at +0x6B4 are its centre. Walking both arenas tried, a robo stays within 11.5 to 52.5 across and 11 to 48.8 deep; the Holosseum picture's floor spans x 75-166 and y 27-116 (the walls' centres put a unit at 2.1 pixels across and 2.33 deep: x = 2.1 * across + 53.9, y = 2.33 * deep + 1.2). The HUD is BG0: YOU at x 64-95, y 2-11, ENEMY at x 64-95, y 11-20. The battery save is a 64 Kbit EEPROM; the owner's `.sps` comes out of `tools/sharkport.py` in the game's order and needs each 8-byte block reversed for mGBA.

## Not covered yet

- **Battles with more than two robos** (if the story has any): only the first two battle records are marked.
- **Other holosseums.** Battles reached: Basic Stage A (No-Limit Battle levels 1 and 2 at the Ultimate Fort) and Practice Stage (the owner's story battle in the lounge). Another arena of another size would put the markers in the wrong places (CRGX-8).
- **Scenario battles without a pre-battle menu**, if any: the logo (CRGX-5). The one story battle seen (the owner's states, Dec 5) has the menu.
- **VS Battle** needs a second cartridge over the link cable: its waiting screen is mode 0 (the logo); a linked battle hasn't been tried.

## How the states were made

From the owner's save (`saves/ARJJ-gameshark-10750.sav` in the fixtures, from their `.sps`: Masters Isle, 9:58 played), in the harness: the title, Continue, file 2, Scenario Mode, out of the house, Makano City's map to Masters Isle, the Ultimate Fort, No-Limit Battle Level 1, its pre-battle menu, Holosseum info, Start battle; the same steps on both translations. A round 2 was reached by setting the opponent's HP (0x02039424) to 0 in the first fight (a poke: the win banner and results that follow are the game's own). The `jp-owner-*` states are the owner's own (Dec 5, 2026: Makano City early in the story, a story battle's pre-battle menu in the lounge, its countdown, and Holosseum info for Practice Stage). The arena's bounds come from random walks of a few thousand steps in both arenas (the player's floor position logged every 8 frames).

## For the merge

- Changelog (New games): **Custom Robo GX** (Japan, and its Full English v1.0.1 and v0.3 translations): in a battle, the second screen shows the arena from above, the game's own Holosseum info screen, taken in the menu before the battle; the logo everywhere else.
- Wiki, `wiki/Supported-games.md`: a table row (Custom Robo GX, Japan, romhacks tested: Full English v1.0.1, English v0.3) and the section:

  ### Custom Robo GX

  In a battle, the second screen shows the whole holosseum from above, as the game's Holosseum info screen draws it. It's taken from the menu before each battle, so it isn't there for a battle loaded from a save state made somewhere else; then the logo shows. Everywhere else (the story's scenes, maps, menus and shops) the second screen shows the logo. Played in English with the Full English v1.0.1 or v0.3 translation, it's the same.
