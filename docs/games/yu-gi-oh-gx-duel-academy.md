# Yu-Gi-Oh! GX: Duel Academy (Yu-Gi-Oh! Duel Monsters GX: Mezase Duel King! in Japan)

| | |
|---|---|
| Releases | `BYGE` USA · `BYGP` Europe · `BYGJ` Duel Monsters GX: Mezase Duel King! (Japan) |
| Dumps | `BYGE` cartridge `3b8a00fe` (tested) · `BYGP` cartridge `3fb2abda` (tested) · `BYGJ` cartridge `f4295da8` (tested) |
| Profile | `src/profiles.c`: the `BYGE` entry (gxda_compose, gxda_virt, the addresses in gxdaUS) |
| Tests | `tests/regress/yu-gi-oh-gx-duel-academy.json` (`tools/regress.py yu-gi-oh-gx-duel-academy`) |
| Toggle | `none`: one card at a time, nothing to turn (GEN-14) |
| Status | on its branch (`game/yu-gi-oh-gx-duel-academy`), first side build Dec 18, 2026; Dec 19: the Status about the island, the PDA's Edit Deck |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list yu-gi-oh-gx-duel-academy`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why this screen

As in the other Yu-Gi-Oh! games GBA DS supports, the duel field shows a coloured card back for each card in the hand and, for the card under the cursor, a one-line bar (its name, attribute, level, ATK and DEF). What the card does and its picture are on its **Detail Screen**, a full screen the game opens from the card's commands (Detail Screen, the last of them) or with START in Deck Edit. A two-screen GBA would have kept it up beside the field, as the DS Yu-Gi-Oh! games did on their top screen, so that's the second screen here.

- **Nothing to act on (Philosophy, 2).** The Detail Screen has no cursor or prompt; the field stays on the game screen. It's opened on the hidden copy, so the game being played never opens it or is sent a button (Philosophy, 1 and 3).
- **Only the game's own screen (Philosophy, 4).** The game's Detail Screen, taken whole, at the game's size. In a Timed Duel the game draws its clock over the Detail Screen's lower left corner; it's kept, as the game draws it.
- **When there's no card, say so plainly (Philosophy, 2).** About the island and in its conversations the second screen shows the PDA's Status, opened on the hidden copy; elsewhere out of the duels and Deck Edit (the title, the Duel Results) the logo at half strength; where the cursor isn't on a card the last one stays.
- **No exception.** Nothing here conflicts with the Philosophy page.

## Rules

**GXDA-1. The Detail Screen in a duel.** In a duel (with a rival on the island, a Timed Duel, the tutorial's), while the player moves the cursor freely on the field in their turn, with it on a card the info bar names (a card in their hand, a card on the field: theirs, or the opponent's face-up ones), the second screen shows that card's Detail Screen, the whole screen at the game screen's size, as the game draws it: the card with its picture at the left, its type in the coloured bar and its text at the right, its name along the bottom. It's opened on the hidden copy (A, then Detail Screen, the command A starts on), taken as soon as the cursor has stopped on another card, and again about once a second while it stays. With the Detail Screen open in the game, it's taken as it is.

**GXDA-2. Deck Edit.** In Deck Edit's lists (the Trunk and the Deck), from a place's menu or the PDA's Edit Deck, the second screen shows the Detail Screen of the card under the cursor (START opens it there).

**GXDA-3. Last card stays.** In a duel or Deck Edit, where the cursor isn't on a card that can be looked at (an empty zone, a pile on the field: the Decks, Graveyards and Fusion Decks; the opponent's face-down cards or hand), or the player isn't moving the cursor in their turn (a phase banner, the End Phase, a summon or an attack playing out, the card's commands open, a question the game asks, START's Status / Option menu), the last Detail Screen stays; before the first in a duel or Deck Edit, the logo.

**GXDA-4. Logo elsewhere.** Out of the duels, Deck Edit and the island (GXDA-9) (the title and its menu, the credits, the coin toss and Go First / Go Second, the Duel Results), the second screen shows the logo, idle, and the last Detail Screen is forgotten. The PDA open in the game keeps the picture that was up. So it is from the moment a duel is won or lost (a player's life points are 0).

**GXDA-5. Logo through the opponent's turn.** From the moment the opponent's turn begins until the player's next turn, the second screen shows the logo, idle, and the last Detail Screen is forgotten: the opponent's summons and attacks, their cards named in red in the info bar, and the game's questions whether to activate an effect (where the player may move the cursor to choose a card) included. The player's own End Phase still counts as the player's (GXDA-3).

**GXDA-6. Logo.** The logo is the title screen's emblem (BG1): USA and Europe SHONEN JUMP'S YU-GI-OH! GX Duel Academy, Japan 遊戯王 デュエルモンスターズ GX めざせデュエルキング!, above New Game and the copyright lines (1400 frames from power-on, the title faded in).

**GXDA-7. Game screen untouched.** Nothing leaves the game screen.

**GXDA-9. About the island: the Status.** Out of a duel, on the island's map (back from the PDA too) and in its places, conversations included, the second screen shows the PDA's Status (its Result Record: Win, Loss, Draw, Complete, Written Exam, and the name, title and Duel Points beside it), the whole screen as the game draws it (the owner, Dec 19). It's opened on the hidden copy (START: the PDA, pressed again while the game takes no buttons; UP and LEFT to Status, its top left icon; A) and taken again about once a second. From a duel or the title until the PDA first opens there (the game holds its buttons a while, after a duel, in a conversation, and before the PDA is given in a new game), the second screen shows the logo, not what was up before (the owner, Dec 19); once a Status has been taken, a moment the PDA can't open keeps it.

**GXDA-8. Europe and Japan.** Europe's release and Japan's Mezase Duel King! follow GXDA-1 to GXDA-7 the same way: the same screens and addresses (Japan's commands read 召喚, セット, 詳細表示, its Detail Screen and info bar in Japanese; tried in a Timed Duel from the owner's Japanese save). Europe's starts in English.

## Facts about the game

(Found with the USA release.)

- The display registers tell the screens apart: the duel field BG0CNT `0x000C` BG1CNT `0x0105` (every duel's, the dialogue boxes over it too), the Detail Screen `0x0086` `0x4104` with DISPCNT `0x1F40` (from the field and from Deck Edit), Deck Edit `0x0209` `0x4104` with DISPCNT `0x1D00`. The Detail Screen's fixed pixels: black left of and above the card and between it and the text, the grey `A5A5A5` name bar along the bottom, the dark grey `424242` text panel; its type bar is coloured by the card's kind (yellow for a monster's type, magenta for a Spell's).
- The life points: the player's `0x02022250`, the opponent's `0x02024D58` (the game's own cheat codes: Infinite LP, Instant Win), halfwords. Both are 0 before the first duel since power-on; once a duel is decided the loser's stays 0 until the next.
- `0x02027878`: 2 in the player's turn, 3 in the opponent's (bit 0); the player's End Phase is still 2.
- `0x02028165`: 1 while a cursor moves freely on the field (also in the opponent's turn, when the player chooses a card to activate after answering Yes to the game's question), 0 with the commands, a question or a banner up.
- The field cursor's place `0x02028188` to `0x0202818A` (its meaning isn't plain: the three bytes are used together as the subject).
- The card's commands on the field: a list beside the card (Summon, Set, Detail Screen; Activate Effect, Detail Screen...), Detail Screen always the last and the one A starts on, the chosen command's icon a sprite at its left (the magnifier for Detail Screen: tile 448). B on the field asks "Will you end the Main Phase?" (Enter Battle Phase, End Turn, Continue Main Phase); START opens Status / Option / Return to Duel; R turns the field's view.
- The info bar at the bottom of the field: the card's name in blue (the player's) or red (the opponent's), its attribute, level, ATK and DEF at the right; a pile's name and count (Deck:43, Graveyard:0, Fusion Deck:2) in another colour at the right.
- Deck Edit: START opens the Detail Screen of the card under the cursor (A opens a command bar). The card's number, shown beside its stars, is at `0x0200BB7B` (two bytes).
- The PDA's Send Mail asks a rival for a duel the next morning; your room's menu has Go to sleep and Do "Timed Duel" (Duel Puzzles). The owner's USA save (`saves/BYGE.sav`) is on Saturday night with every card; the Japanese one (`saves/BYGJ.sav`) is mid-game.

## Known issues

- A card that changes under a cursor that hasn't moved shows at the next refresh, about a second later.
- The tutorial's duels count as duels: their cards' Detail Screens are shown.
- Link duels haven't been tried (they need a second GBA).

## Not covered yet

- A duel in the European release (GXDA-8): only its logo has a case (no save, and a new game starts with the tutorial); its life points' addresses are the USA release's (`tools/romxref.py`), the rest assumed.
- The duel's card lists (a Graveyard opened from its pile), if the game has them.
- Choosing a target (an attack's, a card effect's): the hidden copy's A finds no Detail Screen command there, so the last card stays; no state yet.

## For the merge

Changelog line (New games):

- Yu-Gi-Oh! GX: Duel Academy (Duel Monsters GX: Mezase Duel King! in Japan): the Detail Screen of the card under the cursor in duels and Deck Edit; the PDA's Status about the island.

Wiki section (Supported games):

### Yu-Gi-Oh! GX: Duel Academy

In a duel, the second screen shows the Detail Screen of the card under your cursor (its picture, type and text), as the game draws it, for the cards in your hand and on the field (yours, and your opponent's face-up ones), in Timed Duels too; and in Deck Edit, for the card under the cursor. Where the cursor isn't on a card, the last one stays. On the island and in its conversations, it shows your PDA's Status (Result Record). In your opponent's turn and on the title, it shows the logo. USA, Europe and Japan (Duel Monsters GX: Mezase Duel King!).
