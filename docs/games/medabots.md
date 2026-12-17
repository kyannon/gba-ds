# Medabots (Metabee / Rokusho; Medarot Ni Core: Kabuto / Kuwagata in Japan)

| | |
|---|---|
| Releases | `A8BE` Metabee (USA) · `A8BP` Metabee (Europe) · `A8BS` Metabee (Spain) · `A9BE` Rokusho (USA) · `A9BP` Rokusho (Europe) · `A9BS` Rokusho (Spain) · `A5KJ` Medarot Ni Core: Kabuto (Japan) · `A5QJ` Medarot Ni Core: Kuwagata (Japan): two versions of one game, every release with the same addresses and screens. Not covered (no dump in the fixtures): the Virtual Console dumps of `A8BP`, `A9BP`, `A9BE`, `A5KJ` (Rev 1) and `A5QJ` |
| Dumps | `A8BE` cartridge `59f208fc` (tested), Virtual Console `dff9a0b1` (tested) · `A8BP` cartridge `50927f3e` (tested), Virtual Console `3524f206` · `A8BS` cartridge `7e907ec8` (tested) · `A9BE` cartridge `e144ded2` (tested), Virtual Console `c90732d5` · `A9BP` cartridge `a519feb5` (tested), Virtual Console `e37a0705` · `A9BS` cartridge `046d86c4` (tested) · `A5KJ` cartridge `3fcaf2d0` (tested), Rev 1 `3f15feaa` (tested), Rev 1, Virtual Console `f74c1fa3` · `A5QJ` cartridge `285fe485` (tested), Virtual Console `2c613def` |
| Profile | `src/profiles.c`: the `MB_PROFILE` entries, three for the eight codes (`mb_pages`) |
| Tests | `tests/regress/medabots.json` (`tools/regress.py medabots`) |
| Toggle | `pages`: one BUILD screen per Medabot owned (MB-2) · GEN-14 |
| Status | on its branch (`game/medabots`), first side build Dec 16, 2026 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list medabots`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

Not to be confused with Medabots AX, a different game.

## Why these screens

Walking around, B opens a menu whose first item is the **MEDAWATCH**; its first item, **MEDABOTS**, lists the Medabots the player owns in nine pods, and A on one opens its **BUILD** screen: the Medabot's picture and name, its medal and level, and its four parts with their levels. That's the team at a glance, so the second screen shows each Medabot's BUILD screen in turn. In a battle, the command dial at the bottom has a **Status** command: the battle's Status screen, with the Medabot's parts and the armor left on each. While the player is choosing a command, it's what matters. While the battle plays out there's nothing to choose (the owner's request, Dec 16, 2026).

## Rules

**MB-1. Logo.** The logo is the title's lettering: BG0's emblem and the MEDABOTS outline with the sprites' letters and the version under them (Metabee Version, Rokusho Version; in Japan メダロット弐 CORE with Kabuto Version or Kuwagata Version), each release its own; without the green circuit board behind it, PRESS START or the copyright lines.

**MB-2. Walking around: each Medabot's BUILD screen.** While the player walks around with the Medawatch, the second screen shows, opened on the hidden copy (B's menu, MEDAWATCH, MEDABOTS, a Medabot's pod and A), the BUILD screen of each Medabot the player owns, in the pods' order (down each column of three, then the next column), one page each, turning every 5 seconds (Auto-rotate, GEN-14; by hand with the toggle). Left out, as they're for the hidden copy and not the player: the REBUILD and DETAILS prompts under the name plate (painted over with the screen's own hexagon background) and the arrows either side of the medal (Philosophy, "nothing there should make you look twice"). The screens are taken as soon as the player walks around, again every few seconds, and at once on coming back from a battle.

**MB-3. In a battle, the player's turn: the Status.** While the battle's command dial is up (the player choosing what the Medabot does), the second screen shows the battle's Status for that Medabot, opened on the hidden copy (the dial turned to Status, A): its picture, medal, parts and the armor left on each, and its name; without the arrow at its little figure (the cursor) and SIDE CHANGE with its R prompt (painted over with the hexagon background). It's taken as soon as the dial comes up, so it's that turn's.

**MB-4. In a battle, the battle playing out: the logo.** While the command dial isn't up (the Medabots acting, the opponent's turn, the robattle's animations and messages), the second screen shows the logo. The last picture comes back as soon as the dial does, until the new one is taken.

**MB-5. A MEDAWATCH screen or the Status open in the game: the logo.** While the player has the MEDAWATCH, its MEDABOTS list, a BUILD screen (or the MEDALS and MEDAPARTS screens) or the battle's Status open in the game, the second screen shows the logo, not the same screen twice; the last picture comes back as it closes.

**MB-6. Before the Medawatch, and away from the field and battles: the logo.** Before the player has the Medawatch (nothing can be taken), on the title and file menus, in the opening and in scenes of their own (not drawn on the field or a battle's screen), the second screen shows the logo.

**MB-7. A conversation, a scene on the field, a shop: the last picture.** Where the field is up but the menu can't be opened (a conversation, a scene played on the field, a shop's menu), the BUILD screens taken last stay (GEN-3); before any were taken, the logo.

## Addresses

The same in every release (checked with `tools/romxref.py` from `A8BE` for the list's cursor, and by playing `A8BE` and `A9BP`):

| Address | What |
|---|---|
| `0x030004CE` | B's menu cursor: 0 MEDAWATCH |
| `0x030004CF` | the MEDAWATCH's cursor: 0 MEDABOTS |
| `0x03000491` | the MEDABOTS list's cursor: the pod, 0 to 8, three to a column (DOWN goes round a column, RIGHT to the next) |
| `0x03002832` | 1 walking around with B's menu closed, 0 with it open |
| `0x03001880` | 0 while the battle's command dial is up, 1 while the battle plays out |
| `0x03001881` | the command dial's command: 0 Medaparts, 1 MF, 2 Status, 4 Rotation, 5 Auto |

The screens are told apart by their BG settings, masked `0xFF03` (the maps, sizes and priorities; the tiles' bases move): BG3CNT `0xEE03` the field, `0x1B03` a battle and its Status (bit 14 aside); BG1CNT `0x1801` with BG2CNT `0x1902` the MEDAWATCH's screens. Pixels: the watch's rim (40, 60) `D6CEDE`; the name plate's red rim (15, 121) `FF8484` on the list and BUILD, BUILD's cross (20, 150) `7B7BB5`; a pod with a Medabot has its medal's gold (12, 140) `D6AD00` on the plate under the name (brown `AD7B00` without); the Status's armor bar (184, 44) `00F7F7`.

## Not covered yet

- Cases in the other releases: only `A8BE` (the owner's states and a battery save) and `A9BP` (a GameShark save with three Medabots) have states past the opening; the others are tested on their logos only. The Japanese releases' screens are taken to be the same (the same code, by `romxref`) but aren't tried.
- A team of more than three Medabots, and a Medabot reordered into a later pod (SELECT's REORDER): the pods are walked in turn, but no save has one.
- The Status in a battle with more than one Medabot on the player's side (whose turn the dial is for).

## For the merge

Changelog line (New games):

- Medabots (Metabee and Rokusho; Medarot Ni Core: Kabuto and Kuwagata in Japan): walking around, each Medabot's BUILD screen from the MEDAWATCH, turning every 5 seconds; in a battle, the Status of the Medabot choosing its command, and the logo while the battle plays out.

Wiki section (Supported games):

### Medabots

Walking around, the second screen shows the BUILD screen of each Medabot you own, from the MEDAWATCH, one at a time, turning every 5 seconds (or by hand with the contextual toggle). In a battle, while you choose a command, it shows the battle's Status for that Medabot: its parts and the armor left on each. While the battle plays out, and before you have the Medawatch, it shows the logo. Metabee and Rokusho in every region, and Medarot Ni Core: Kabuto and Kuwagata in Japan.

## How the states were made

- `us-menu-open`, `us-battle-dial`: the owner's bug reports from the device (Dec 16, 2026): B's menu open in the player's house; a battle's command dial up.
- `us-battle-play`: from `us-battle-dial`, Medaparts chosen and the attack playing out (harness).
- `us-medawatch-open`: from `us-menu-open`, MEDAWATCH > MEDABOTS > Metabee's BUILD screen open (harness).
- `us-dialogue`: a GameShark save (`medabots.29168.xps`, already in mGBA's byte order) loaded, CONTINUE, the network shop's conversation.
- `us-title`: power-on, START at frame 560, 200 frames on.
- `eu-rokusho-field`: the GameShark save `medabots.4654.sps` (Rokusho, Europe: six medals, three Medabots, before the first battle with Shandy), converted with `tools/sharkport.py --magic MEDAROT2`, CONTINUE, standing in the lab.
