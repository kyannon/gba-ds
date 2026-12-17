# DemiKids (Light Version / Dark Version)

| | |
|---|---|
| Releases | `AL4E` Light Version (USA) · `AC5E` Dark Version (USA) · `AL4J` Shin Megami Tensei: Devil Children Hikari no Sho (Japan) · `AC5J` Shin Megami Tensei: Devil Children Yami no Sho (Japan): two versions of one game, the same screens in every release found |
| Dumps | `AL4E` cartridge `dc4357c4` (tested) · `AC5E` cartridge `1bab58bd` (tested) · `AL4J` cartridge `5d7ee5af` (tested) · `AC5J` cartridge `e0e153b7` (tested) |
| Profile | `src/profiles.c`: the `DK_PROFILE` entries, one for the USA's two codes and one for Japan's (`dk_pages`) |
| Tests | `tests/regress/demikids.json` (`tools/regress.py demikids`) |
| Toggle | `pages`: one page per ally on a Status screen (DK-3, DK-4) · GEN-14 |
| Status | on its branch (`game/demikids`), first side build Dec 16, 2026 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list demikids`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

START opens Akira's menu: his panel (level, experience, Macca, the level to go) and, before he has the Vinecom, two buttons, Item and Save. Once he has it, the **Vinecom**'s **Status** lists the allies (demons) with their HP and MP, the one under the cursor drawn large beside the list. In a battle, the commands' **Status** shows the same for the allies in the fight. Those are the party at a glance, so the second screen shows them, an ally at a time (the owner's request, Dec 16, 2026, with three states from the device).

## Rules

**DK-1. Logo.** The logo is cut out of the title picture (one picture, on BG3), each release its own, with nothing of the sky, the characters or PUSH START. In the USA (*an exception, the owner's request, Dec 17, 2026*): the DemiKids lettering with its outline (without the red 真・女神転生 above Kids), the sphere below it with its Light Version or Dark Version lettering across it, and the DemiKids lettering moved down to sit directly above the version's lettering, over the top of the sphere. In Japan: the gold デビルチルドレン with its black outline, and just below it (moved up: the emblem between them is left out, so the gap closes; the owner's request, Dec 17, 2026) the book's name with its outline (光の書 black outlined in white, 闇の書 white outlined in black); not the red 真・女神転生, the wings or the emblem between them.

**DK-2. Walking around, no Vinecom yet: START's menu.** While Akira walks around before he has the Vinecom, the second screen shows START's menu, opened on the hidden copy: his panel, without the Item and Save buttons or their hexagons at the right (the owner's request: the menu's commands are for the hidden copy, not the player). It's taken as soon as he walks around, and again every few seconds.

**DK-3. Walking around with the Vinecom: its Status, a page per ally.** Once Akira has the Vinecom, the second screen shows its Status instead (START's menu, Vinecom, Status, on the hidden copy): the allies' list with the one under the cursor drawn large, a page for each ally (the cursor on each in turn, top to bottom), turning every 5 seconds (Auto-rotate, GEN-14; by hand with the toggle). The cursor (the hand) and Select under the large picture are left out (Philosophy, "nothing there should make you look twice").

**DK-4. In a battle: the battle's Status, a page per ally.** In a battle, once the commands are up, the second screen shows the commands' Status (opened on the hidden copy), a page per ally in the fight as DK-3, without the hand or Select; it stays through the battle's turns and messages, and is taken again as each round's commands come up. A battle loaded before its commands come up has nothing yet: the logo.

**DK-5. A conversation: the logo.** While a conversation's box is up on the field (a character's line with their portrait, a story scene told on the field), the second screen shows the logo; the last pages come back as the box closes (the owner's request: cutscenes show the logo).

**DK-6. A menu open in the game: the logo.** While START's menu, the Vinecom, a Status screen, Items or another of the game's menus is open in the game, the second screen shows the logo, not the same screen twice; the last pages come back as it closes.

**DK-7. The title and the opening: the logo.** On the title and its file menu, and through the opening and scenes of their own (not on the field), the second screen shows the logo.

## Addresses

The screens are told apart by their BG settings, the same in every release found:

| Register | Value | What |
|---|---|---|
| BG1CNT | `0x1D81` | the field (and the title, a picture on the field's layers) |
| BG1CNT, BG3CNT | `0x1D09`, `0x1F03` | START's menu |
| BG1CNT, BG3CNT | `0x1D09`, `0x1F83` | the Vinecom's VINE menu |
| BG1CNT, BG3CNT | `0x1D09`, `0x1F02` | a Status screen (the Vinecom's and the battle's) |
| BG1CNT | `0x1D01` | Items |
| BG0CNT | `0x4C83` (masked `0xFF03`) | a battle |

A conversation's box is BG0's map at `0x0600E000` with tiles in palette 14. A Status screen's cursor is its hand, sprite tile 1020 in palette 14, on the ally's row (rows 32 apart from row 8). The battle's Status command is the bottom right of its commands, highlighted `42FF63` at (170, 108). START's menu's buttons and hexagons are its sprites right of x 140.

## Not covered yet

- Light Version (`AL4E`) and the Japanese releases (`AL4J`, `AC5J`) past their logos: no state of their play; their screens are taken to be the Dark Version's.
- A battle with more than one ally in it (the battle's Status's pages).

## For the merge

Changelog line (New games):

- DemiKids (Light and Dark Version; Shin Megami Tensei: Devil Children Hikari no Sho and Yami no Sho in Japan): walking around, the Vinecom's Status an ally at a time (START's menu before you have it); in a battle, the battle's Status; the logo in conversations.

Wiki section (Supported games):

### DemiKids

Walking around, the second screen shows the Vinecom's Status: your allies, one drawn large at a time, turning every 5 seconds (or by hand with the contextual toggle). Before you have the Vinecom, it shows START's menu with Akira's level and experience. In a battle it shows the battle's Status, the same way. In conversations, on the title and with a menu open, it shows the logo: DemiKids over the version's sphere (in Japan, デビルチルドレン with the book's name just below it). Light and Dark Version in the USA, and Shin Megami Tensei: Devil Children Hikari no Sho and Yami no Sho in Japan.

Exception for Philosophy's list: DemiKids' logo (USA) with its DemiKids lettering moved down from the top of the title onto the version's sphere.

## How the states were made

- `us-dark-classroom` and `us-dark-pause-open`: the owner's bug report "Pause status menu" (Dec 16, 2026): the rewound moment (the classroom, free to walk) and the report's own (START's menu open).
- `us-dark-vinecom-open`: the owner's report "Vinecom" (the Vinecom's Status open); `us-dark-vinecom`: from it, B three times back to the field (harness).
- `us-dark-battle-status-open` and `us-dark-battle-message`: the owner's report "Battle status" (the battle's Status open) and its rewound moment (Gargoyle appears); `us-dark-battle`: from the rewound moment, A, the commands up (harness).
- `us-dark-talk`: the classroom's rewound moment played on (the owner's keys): Amy's line.
- `us-dark-title`: power-on, START three times, 80 frames apart.
