# Yu-Gi-Oh! Worldwide Edition: Stairway to the Destined Duel (Yu-Gi-Oh! Duel Monsters International: Worldwide Edition in Japan)

| | |
|---|---|
| Releases | `AYWE` USA · `AYWP` Europe · `AYWJ` Duel Monsters International: Worldwide Edition (Japan; its cartridge and Rev 1) · `AY6J` Duel Monsters 6 Expert 2 (Japan), the game Worldwide Edition remakes. Not covered (no dump in the fixtures; No-Intro lists them without a game code): the Early Days Collection re-releases of the USA, Europe and Japanese International releases and of Expert 2 |
| Dumps | `AYWE` cartridge `39b5e771` (tested) · `AYWP` cartridge `aca5ffc6` (tested) · `AYWJ` cartridge `98507497` (tested), Rev 1 `1becf9d3` (tested) · `AY6J` cartridge `a7054d60` (tested) |
| Profile | `src/profiles.c`: the `AYWE` entry (wwe_compose, wwe_virt: The Eternal Duelist Soul's eds_compose_for and eds_virt_for with Worldwide Edition's addresses, wweUS); variants `AYWP` and `AYWJ` (the same addresses; wwe_intl: Japan's title), `AY6J` (wwe_expert2: Expert 2's addresses, wwe6J) |
| Tests | `tests/regress/yu-gi-oh-worldwide-edition.json` (`tools/regress.py yu-gi-oh-worldwide-edition`) |
| Toggle | `none`: one card at a time, nothing to turn (GEN-14) |
| Status | on its branch (`game/yu-gi-oh-worldwide-edition`), first side build Dec 18, 2026 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list yu-gi-oh-worldwide-edition`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why this screen

Worldwide Edition is the same kind of game as [The Eternal Duelist Soul](yu-gi-oh-the-eternal-duelist-soul.md), on the same engine with the same screens: the duel field shows a coloured card back for each card in the hand and a one-line bar (name, attribute, level, ATK and DEF) for the card under the cursor. The card's picture, type and text are on its **Card View**, a full screen the game opens from the card's commands. A two-screen GBA would have kept Card View up beside the field, as the DS Yu-Gi-Oh! games did on their top screen, so that's the second screen here.

- **Nothing to act on (Philosophy, 2).** Card View has no cursor, prompt or arrow; the field stays on the game screen. It's opened on the hidden copy, so the game being played never opens it, pauses or is sent a button (Philosophy, 1 and 3).
- **Only the game's own screen (Philosophy, 4).** Nothing is drawn for it: the game's Card View, taken whole, at the game's size.
- **When there's no card, say so plainly (Philosophy, 2).** Out of the duels, on the Battle City map and in conversations the second screen shows the logo at half strength; where the cursor isn't on a card the last one stays.
- **No exception.** Nothing here conflicts with the Philosophy page.

## Rules

**WWE-1. Card View in a duel.** In a duel, while the player moves the cursor freely on the field in any phase of their turn, with it on a card they can look at (a card in their hand, a monster or a Magic or Trap card on the field: theirs, face-up or face-down, or the opponent's face-up ones; the cards the info bar at the bottom names), the second screen shows that card's Card View, the whole screen at the game screen's size, as the game draws it: the card with its picture, its name in the blue bar, its type and its text. It's opened on the hidden copy (A, then Card View, the first command, which A always starts on), taken as soon as the cursor has stopped on another card, and again about once a second while it stays. With Card View open in the game, it's taken as it is. While the player chooses the monster to attack, the hidden copy backs out of the choice and opens the Card View of the opponent's monster under the cursor, as in The Eternal Duelist Soul.

**WWE-2. Card lists in a duel.** In a duel's card lists (a Graveyard, Removed Cards or a Fusion Deck, opened from its pile on the field), the second screen shows the Card View of the card under the list's cursor (A in the list opens it).

**WWE-3. Deck & Trunk.** In Deck & Trunk's lists (Trunk, Main Deck and Side Deck; L and R switch), the second screen shows the Card View of the card under the cursor (A, then Card View, the first command).

**WWE-4. The cards won.** After a duel is won, in the list of the cards from the chosen booster pack, the second screen shows the Card View of the card under the cursor (A in the list opens it).

**WWE-5. Last card stays.** In a duel, Deck & Trunk or a card list, where the cursor isn't on a card that can be looked at (an empty zone, a pile on the field, the opponent's face-down cards or hand), or the player isn't moving the cursor in their turn (a phase change, an attack or a summon playing out, the card's commands open, "End your turn?", the language screen START opens), or the player is choosing a card for an effect, the last Card View stays; before the first in a duel, the logo.

**WWE-6. Logo elsewhere.** Out of the duels (from the moment one is won or lost: YOU WIN / YOU LOSE) and those card screens (the title, the Battle City map, the R menu, conversations, rock-paper-scissors and first-or-second before a duel, the booster pack choice), the second screen shows the logo, idle, and the last Card View is forgotten.

**WWE-7. Logo between turns.** From the moment the player ends their turn ("End your turn?" answered YES) until a card can be shown again, the second screen shows the logo, idle, and the last Card View is forgotten: through the opponent's whole turn, and in the player's next turn until the cursor is on a card (the Draw Phase starts on the Deck).

**WWE-8. Logo.** The logo is the title screen's emblem (layers BG0 to BG2), above New Game / Continue and the copyright line. USA: YU-GI-OH! over Worldwide Edition and Stairway to the Destined Duel; Europe's YU-GI-OH! has the kanji 遊戯王 behind it; Japan's International: 遊戯王 over デュエルモンスターズ インターナショナル and Worldwide Edition. The three releases share every address and screen; Japan's starts in Japanese (the duel's info bar and Card View in Japanese, told apart the same way).

**WWE-9. Duel Monsters 6 Expert 2.** The Japanese original (`AY6J`) is the same engine with its RAM elsewhere: it follows WWE-1 to WWE-7 the same way (its Card View label 詳細表示, the screens' registers, Card View's pixels and the commands' sprites the same). Its logo is the title's 遊戯王 デュエルモンスターズ エキスパート2 lettering (sprites), above Press Start.

**WWE-10. Game screen untouched.** Nothing leaves the game screen.

## Facts about the game

(Found with the USA release; Europe and Japan's International have the same addresses, `tools/romxref.py` and peeks; Expert 2's are each Worldwide Edition's moved by -0x6C60.)

- The display registers are The Eternal Duelist Soul's (USA): the duel field BG0CNT `0x0007` BG1CNT `0x8106`, Card View `0x0044` `0x0186` (wherever it's opened from), a duel's card list `0x0004` `0x0104` (DISPCNT `0x1F00`), Deck & Trunk `0x1800` `0x1A01` (DISPCNT `0x7F00`), the cards won `0x0004` `0x0105` with DISPCNT `0x1F40`. Card View's fixed pixels (the blue name bar's end `0000FF`, the darker bar `000084`, the black round the card) are EDS's.
- The RAM is EDS's moved by -0x300 (Expert 2: by -0x6F60): `0x0201AAAC` 0 in a duel (Expert 2 `0x02013E4C`), `0x0201D4E0` the duel's state (6 in it), `0x02015BE8` the duel's step (3 to 5 the player's turn, 6 to 8 handing over and the opponent's turn), `0x0201AAF2` the turn count (bit 1 the opponent's), the field cursor `0x0201D4D4` side, `0x0201D4D8` zone (0 monsters, 5 Magic & Trap, `0x0B` the hand, `0x0C` to `0x0E` the piles), `0x0201D4DC` column, `0x0201D4B8` bit 3 while it moves freely, the lists' cursor `0x02014F74`, Deck & Trunk's `0x0201DE40` (row) and its list `0x0201F864` (Expert 2 `0x02018C7C`; not moved like the rest), the life points `0x02018FE4` (player) and `0x02019D48` (opponent), the hand `0x02019668`.
- The card's commands on the field: the magnifier a 16x16 sprite of tile 548, the chosen command's name a 32x16 sprite of tile 612 at its x when Card View is chosen (EDS's).
- B on the field asks "End your turn?" (YES / NO); START opens the language screen (six flags), in a duel too; R on the Battle City map opens the menu (Deck & Trunk, Misc, Link Duel, Option).
- The owner's USA save (`saves/AYWE.sav`, from the GameShark `.sps`) is mid-game in Battle City.

## Known issues

- Choosing the monster to attack (WWE-1) and a card effect's choice weren't reached in the states: they're EDS's code, untried here.
- A card that changes under a cursor that hasn't moved shows at the next refresh, about a second later.
- Link Duel hasn't been tried (it needs a second GBA).
- Europe's and Japan's International releases were tried in a duel and on their logo only; Expert 2 in a duel (the hand, Card View open) and on its logo.

## Not covered yet

- The attack target's Card View (WWE-1): no state yet.
- The Early Days Collection re-releases (no dump in the fixtures).

## For the merge

Changelog line (New games):

- Yu-Gi-Oh! Worldwide Edition: Stairway to the Destined Duel (Duel Monsters International: Worldwide Edition in Japan, and its original, Duel Monsters 6 Expert 2): the Card View of the card under the cursor in duels, the card lists, Deck & Trunk and the cards won, as in The Eternal Duelist Soul.

Wiki section (Supported games):

### Yu-Gi-Oh! Worldwide Edition: Stairway to the Destined Duel

In a duel, the second screen shows the Card View of the card under your cursor (its picture, type and text), as the game draws it, for the cards in your hand and on the field (your own, face-down too, and your opponent's face-up ones), in the Graveyard and other lists, in Deck & Trunk and in the cards you win after a duel. Where the cursor isn't on a card, the last one stays. Between turns, on the Battle City map, in conversations and on the menus, it shows the logo. USA, Europe and Japan (Duel Monsters International: Worldwide Edition), and its Japanese original, Duel Monsters 6 Expert 2.
