# Golden Sun (Ougon no Taiyou: Hirakareshi Fuuin in Japan)

| | |
|---|---|
| Releases | `AGSE` USA, Europe (English) · `AGSD` Germany · `AGSF` France · `AGSI` Italy · `AGSS` Spain · `AGSJ` Japan (each tried walking about; battles in `AGSE`, `AGSD` and `AGSJ`) |
| Dumps | `AGSE` cartridge `e1fb68e8` (tested) · `AGSD` cartridge `1053dce4` (tested) · `AGSF` cartridge `f6521161` (tested) · `AGSI` cartridge `f3128812` (tested) · `AGSS` cartridge `c63008d6` (tested) · `AGSJ` cartridge `fb96d9de` (tested) |
| Profile | `src/profiles.c`: the `AGSE` entry (gs_compose); variant `AGSD` (its battle bytes 0x10 higher) |
| Tests | `tests/regress/golden-sun.json` (`tools/regress.py golden-sun`) |
| Toggle | `pages`: the party's members, in turn, walking about (GS-2) and in a battle (GS-7) · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list golden-sun`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**GS-1. Status screen.** Walking about (where SELECT opens the menu), the second screen shows the Status screen (SELECT, the last icon, Status, then A), the whole screen at the game screen's size, as the game draws it but for the hand pointing at the party member (left out: the window's own colour there, as with no cursor; until the v1.9 test builds it showed) and the box at the top right with its L-R: Rearrange / A: Details prompt, left out: black there, as between the game's windows. (Until v1.4.2's later test builds the prompt box showed.) It's opened on the hidden copy at every map refresh (straight after a battle too), so it stays up to date without the player opening it. On the world map, its own map instead (GS-9). With the Status screen, or another of the menu's screens (Psynergy, Item), open in the game, the same: the Status, opened afresh.

**GS-2. Every party member in turn.** The Status screen turns through the party (RIGHT on the hidden copy, as many as there are, back to the first), one every 5 seconds, and keeps turning at that pace through each refresh, starting again at the first after a battle (as the battle's pages do at each turn: GS-7).

**GS-3. Last one stays.** Walking about, where the menu can't be opened (a conversation, a scene), the last Status pictures stay; before the first, the logo.

**GS-4. Title.** On the title screen (told by its emblem) the second screen shows the logo, and no captures are tried there. After a soft reset, from the start-up logos on. In the credits and after them too. (Until Dec 28, 2026 the last Status stayed through all of those.)

**GS-5. Logo.** The logo is the title's GOLDEN SUN emblem with its ™ (® in France and Japan; BG2, taken from power-on, frame 420), without the black round it. Black closed in by the emblem or its letters stays, solid, and in Japan the subtitle's dark outline too.

**GS-6. Game screen untouched.** Nothing leaves the game screen.

**GS-7. A battle, choosing.** In a battle, while the player chooses what to do (the party menu: Fight, Flee, Status; a character's menu; picking a target), the second screen shows the battle's own Status screen, a page per fighter, as on the Status walking about (GS-2): the one choosing first (the party's first in the party menu), then the others in the party's order (R on the hidden copy, until the first comes round again), one every 5 seconds, back to the one choosing. With the contextual toggle on (GEN-14) the pages turn by hand too, and with Auto-rotate off they turn only by hand. Each page as the game draws it but for its "Use the L & R buttons to switch between characters." line and the hand pointing at the character's name, left out (the window's own colour there; until v1.4.2's later test builds the line showed, until the v1.9 test builds the hand did, and until then only the one choosing's page was shown). Opened on the hidden copy (back to the party menu, Status, A, then R through the party), and again as soon as the next character's turn to choose comes, the first turn too: the pages start again at the new one choosing, the toggle on or off. With the battle's Status open in the game, the one choosing's. The same wherever the party menu's cursor is. (Until Dec 28, 2026 it wasn't taken with the cursor on Flee or Status.) Until that picture is taken, the logo: never the Status from walking about. Nor the other way round: out of the battle, by fleeing at once too, the logo until the Status from walking about is taken. (Until Dec 28, 2026 the battle's Status could stay after fleeing, for as long as a whole scene.)

**GS-8. A battle playing out.** In a battle, while it plays out (from its start, with the enemies appearing, through the party's and the enemies' moves and its messages), the second screen shows the logo, and the pictures from walking about are dropped: after the battle they're taken again. The same in the battle a Djinni shows how to fight with, which plays by itself, its menus too. (Until Dec 28, 2026 the Status from walking about stayed through it.)

**GS-9. World map.** On the world map, the second screen shows the game's own map, the one R opens, instead of the Status: as the game opens it, centred where the game centres it, with "Present location" and the pointer, the white dot at its tip (your spot, which blinks in the game) always lit. It's opened on the hidden copy at every map refresh, so the pointer follows you, and at once on coming to the world map, from a town or out of a battle. Into a town, the Status again; until each is taken, the other stays. With the menu open there (its Status too), or the map itself, moved about or not, the same: the map at your spot. If R opens no map, the Status. The pointer is an exception to "no cursor on the second screen": the owner's wish, Dec 28, 2026 (until then the Status showed on the world map).

## Not covered yet

- Battles in the French, Italian and Spanish releases: their Status walking about is checked; in battles they use the USA release's addresses (Germany's, 0x10 higher, are checked: gs-de-battle; Japan's, the USA's, by the recorded run, Dec 28, 2026). A battle state from one of them would settle it; if they differ, the battle shows the logo.
