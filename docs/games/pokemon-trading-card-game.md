# Pokémon Trading Card Game

| | |
|---|---|
| Releases | `c6ge` USA, Australia (Game Boy Color) · `cfas` Europe (English, French, German) · `c30y` Europe (English, French, German; Rev 1) · `clbb` Europe (English, Spanish, Italian) · `clvo` Europe (English, Spanish, Italian; Rev 1) |
| Dumps | `c6ge` SGB Enhanced, GB Compatible `81069d53` (tested) · `cfas` SGB Enhanced, GB Compatible `4523376e` (tested) · `c30y` Rev 1, SGB Enhanced, GB Compatible `942d0b7f` (tested) · `clbb` SGB Enhanced, GB Compatible `966daef1` (tested) · `clvo` Rev 1, SGB Enhanced, GB Compatible `3f1d7e58` (tested) |
| Profile | `src/poketcg.inc` (shared with [Pokémon Card GB 2](pokemon-card-gb-2.md)) and `src/profiles.c`: the `c6ge` entry (`tcg_compose`, `tcg_virt`); Europe's four are variants (`tcg_eur`, `tcg_eur1`) |
| Tests | `tests/regress/pokemon-trading-card-game.json` (`tools/regress.py pokemon-trading-card-game`) |
| Toggle | `pages`: the pages of a card, in turn (TCG-2) · GEN-14 |
| Status | on its branch, `game/pokemon-tcg` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pokemon-trading-card-game`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) and the [Game Boy rules](../GAME-BOY.md).

The owner asked for it to work as the GBA card games do: a card's full details on the second screen wherever it's viewed or selected, in deck building and every part of a duel. The game has a full screen for that, its card page, which START or A opens in nearly every list. So the hidden copy opens it there, as in Yu-Gi-Oh! The Sacred Cards (Philosophy, 1 and 3).

## Rules

**TCG-1. The card under your cursor.** In a list of cards, the second screen shows the card page of the card under the cursor, as the game draws it, at the game screen's size. In a duel: your hand, either discard pile, and any list a card asks you to choose from. Outside a duel: a booster pack's cards, deck building's card list, a deck's own list (START in deck building), your card list, the Card Album, the printer's card list, and cards received from a friend. A card the game gives you (the Legendary Cards, a promotional card) shows as the game announces it, while its tune plays. A new card comes as soon as the cursor has stopped on it, and it's taken again about once a second.

**TCG-2. Every page of it.** A card has up to six pages: an overview (picture, type, HP, attacks, Weakness, Resistance, retreat cost), one or two for each attack's text, and the Pokédex text. A Trainer or Energy card has its text. They take turns, five seconds each, from the first with each new card. With the toggle on (GEN-14), the toggle turns them instead. An attack's page with no text is left out: it says nothing the overview doesn't.

**TCG-3. Your Active Pokémon, in the duel's menu.** With the duel's menu up (Hand, Check, Retreat...), the second screen shows your Active Pokémon's card, with its HP and attached Energy as they are now.

**TCG-4. The Attack menu.** With the cursor on an attack, the second screen shows that attack's text first, if it has any, then the card's other pages (TCG-2).

**TCG-5. Pokémon in play.** In the lists of a side's Pokémon (to attach Energy, evolve, retreat, or use a card or a Pokémon Power on one, and in Check), the second screen shows the Pokémon under the cursor, with its HP and Energy. So does In Play Area (SELECT), for both sides' Pokémon. There, with the cursor on a hand, a discard pile, or the prizes, the last card stays.

**TCG-6. The last card stays.** On your turn, while no card is under a cursor (a message, an attack playing out, a coin toss, the PLAY and CHECK choice, the prizes), the last card stays. With a card page open in the game, the second screen shows the same card, all its pages in turn. An album entry for a card you don't have keeps the last card.

**TCG-7. The logo elsewhere.** On your opponent's turn, from its banner until your next turn's first card, the second screen shows the logo, idle, and the last card is forgotten; if the game asks you to choose a card then (a new Active Pokémon after a Knock Out), that card comes, and the logo is back once you've chosen. So it does once a duel is decided, and outside the card screens: the title, the map, talks, and other menus. The row of card types over a list of cards counts as one of those (deck building, your card list, the printer's list), and so does the deck's own menu (Confirm, Modify, Save...): no card is selected there. Going back down to the cards brings the card under the cursor back. It comes as soon as the card's screen closes. The logo is the title's Pokémon lettering, Poké Ball, TRADING CARD GAME, and orange strokes, without the background, the Energy symbols flying round it, PRESS START, and the copyright lines.

**TCG-8. The game screen is untouched.** Nothing leaves the game screen.

## Addresses

Names from the [pret/poketcg](https://github.com/pret/poketcg) disassembly. The tables are in `src/poketcg.inc`; Europe's were found by matching the code.

- **Which screen is up** is read from the stack, not a mode byte. Each screen waits for the buttons in a loop of its own (`call DoFrame`), and a frame ends inside DoFrame's WaitForVBlank. So DoFrame's return address, 10 bytes above WaitForVBlank's, names the loop. With none there, the game is busy, and nothing changes.
- **The bank** is hBankROM (`0xFF80`), except while the sound's interrupt runs, which puts its own there; the screen's is then on the stack (`push af`).
- **A duel:** wDuelReturnAddress (USA `0xCBE5`) is the stack pointer as it began; the word under it is StartDuel's own call. wDuelistType (`0xCC0D`): 0 on your turn. wDuelFinished (`0xCC07`): not 0 once it's decided. Before a turn starts, hWhoseTurn (`0xFF97`) is `0xC2` for yours.
- **The card page's number:** wCardPageNumber (USA `0xCBC7`): 1 the overview, 2 to 5 the attacks, 6 the Pokédex text, 9 an Energy, 13 and 14 a Trainer. wAttackPageNumber (USA `0xCC04`) from the Attack menu.
- **Buttons:** START opens the page in a duel. Outside one, A does (START there confirms the deck). RIGHT turns pages, and goes from the last to the first.
- **A card received:** the game waits for the tune without drawing a frame (`_ShowPromotionalCardScreen`, USA `6:6683`), so DoFrame isn't on the stack; its call of AssertSongFinished is. The hidden copy ends the tune (wCurSongID, `0xDD80`, `0x80`), and the game opens the page.
- **The opponent's turn:** StartDuel's call of HandleTurn under the duel's stack, and wDuelistType not 0. The game is mostly busy then, so this doesn't wait for a screen of its own.
- **Europe:** work RAM is 1 lower from `0xCAxx` to `0xCBxx` and 7 higher from `0xCExx` on. Rev 1's play area code is 8 bytes further on than the first print's.

## Not covered yet

- **The Card Album, the printer, Gift Center, and the Pokémon Power list:** found in the code, not reached in play.
- **French, German, Spanish, and Italian:** only English was played.
- **Link duels:** need a second Game Boy.

## For the merge

Changelog: "**Pokémon Trading Card Game** (Game Boy Color): the second screen shows the full card under your cursor, page by page: in your hand, the play area, the Attack menu, discard piles, booster packs, and deck building. USA and all four European versions."

Wiki (the card games' page): Pokémon Trading Card Game | USA, Europe | The card under your cursor, with every page of its details, in duels and deck building. Your Active Pokémon in the duel menu.
