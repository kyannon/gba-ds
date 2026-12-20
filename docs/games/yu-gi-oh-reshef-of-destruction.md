# Yu-Gi-Oh! Reshef of Destruction (Yu-Gi-Oh! Duel Monsters 8: Hametsu no Daijashin in Japan)

| | |
|---|---|
| Releases | `AY8E` USA · `AY8P` Europe · `AY8J` Duel Monsters 8: Hametsu no Daijashin (Japan). Not covered (no dump in the fixtures; No-Intro lists them without a game code): the Early Days Collection re-releases (USA; Europe and its v1.1) |
| Dumps | `AY8E` cartridge `09e0c559` (tested) · `AY8P` cartridge `460e073f` (tested) · `AY8J` cartridge `681daf1f` (tested) |
| Profile | `src/profiles.c`: the `AY8E` entry (rsd_compose, rsd_virt: The Sacred Cards' ycs_compose_for and ycs_virt_for with rsdUS); variants `AY8P` (ycs_eur: the USA release's address, a language screen first) and `AY8J` (rsd_jpn: rsdJP) |
| Tests | `tests/regress/yu-gi-oh-reshef-of-destruction.json` (`tools/regress.py yu-gi-oh-reshef-of-destruction`) |
| Toggle | `pages`: the pages of a card's text, in turn (RSD-8) · GEN-14 |
| Status | on its branch (`game/yu-gi-oh-reshef-of-destruction`), first side build Dec 18, 2026: the Deck and Trunk; Dec 19, 2026: duels, walking about (the Status) and every page of a card's text |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list yu-gi-oh-reshef-of-destruction`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why this screen

Reshef of Destruction, The Sacred Cards' sequel on the same engine, is played walking about Domino City and further, duelling with a deck of cards. The card lists (START's Deck and Trunk) show a row per card: its number, name, stars, ATK and DEF. What the card is (its picture, Type, Summon and Cost, and its text) is on its **Details**, a full screen the game opens from the card's popup. A two-screen GBA would have kept the Details up beside the list, as the other Yu-Gi-Oh! games on GBA DS do with their card pages, so that's the second screen here.

- **Nothing to act on (Philosophy, 2).** The Details' text has a ▽ at its end when there's more (DOWN turns to its next page): that's a page-turn prompt, so it's painted out with the panel behind it, from the same picture without its text layer. Nothing else on the page asks for a press. It's opened on the hidden copy, so the game being played never opens it or is sent a button (Philosophy, 1 and 3).
- **Only the game's own screen (Philosophy, 4).** The game's Details, taken whole, at the game's size, but for the arrow.
- **When there's no card, say so plainly (Philosophy, 2).** Everywhere else the second screen shows the logo at half strength.
- **No exception.** Nothing here conflicts with the Philosophy page.

## Rules

**RSD-1. Deck.** In START's Deck (the list of the cards in the deck), the second screen shows the Details of the card under the cursor, the whole screen at the game screen's size, as the game draws it: the card with its picture, its name in the title bar, its Type, Summon and Cost, and its text, every page of it (RSD-8). It's opened on the hidden copy (A, a popup with Details first and chosen, then A), taken as soon as the cursor has stopped on another card, and again about once a second while it stays. With the popup or the Details already open in the game, they're used as they are. The text's page arrows (▽ at the end of its last line, ▲ at the end of its first on a later page) are painted out with the panel behind them.

**RSD-2. Trunk.** In START's Trunk (every card owned), the same: the Details of the card under the cursor.

**RSD-3. Logo elsewhere.** Everywhere else (the title, the name entry, conversations, the city map, the shops), the second screen shows the logo, idle, and the last Details are forgotten. START's menu and its Status keep the picture that was up.

**RSD-4. Logo.** The logo is the title's lettering alone, cut out of the title picture it's painted on (1300 frames from power-on): YU-GI-OH! to its yellow outline, without the red kanji behind it, and RESHEF OF DESTRUCTION to its white outline (DESTRUCTION's U with its spike reaching higher on the right), without the blue swoosh, the stone round it or the picture seen through the letters' own gaps, inside R, O, D and the others (the owner, Dec 19). SHONEN JUMP'S, above YU-GI-OH!'s outline in the USA release, is left out; Europe's lettering is in the same place and cut the same way. Japan's (RSD-5) likewise: its lettering alone (the owner, Dec 19).

**RSD-5. Europe and Japan.** Europe's release (its language chosen first: English is the one the logo takes) has the USA release's address; Japan's Duel Monsters 8 its own (the lists' cursor at `0x0201F5D4`), in Japanese (デッキ, かばん), told apart the same way. Japan's logo is its title's lettering alone: YU-GI-OH!, 遊戯王, デュエルモンスターズ with its navy outline, 破滅の大邪神 with its white-pink rim, Reshef of Destruction, the blue 8 and the ®, without the globe, the ring or the orange stone, nor the globe seen between 破滅の大邪神's strokes; cut out by a stencil drawn on the title (`tools/logo_stencils/rsd_jpn.png`, mask RSDJ).

**RSD-6. Game screen untouched.** Nothing leaves the game screen.

**RSD-7. Walking about: the Status.** Walking about a room or the town, the second screen shows START's Status (Name, Deck Capacity, Duelist Level, Life Points, Money), the whole screen as the game draws it. It's opened on the hidden copy (START, UP to Status at the top of the menu, A) and taken again about once a second. While START's menu or the Status is open in the game, the picture stays (the owner, Dec 19).

**RSD-8. Every page of a card's text.** A card's Details (RSD-1, RSD-2, RSD-9) is taken with every page of its text: the first as it opens, then DOWN for each next one until the text stays the same. The pages take turns on the second screen, four seconds each, the first again after the last; with the toggle on (GEN-14), the toggle button turns them instead (the owner, Dec 19).

**RSD-9. Duels: the card under the cursor.** In a duel, the second screen shows the Details of the card under the field's cursor (the hand, the player's and the opponent's rows), with every page of its text (RSD-8). It's opened on the hidden copy (B: the popup, Details first and chosen; A), taken as soon as the cursor has stopped on another card, and again about once a second. Where no Details open (an empty square, the opponent's turn), the last picture stays. USA and Europe; Japan's duels are untested (no state).

## Facts about the game

- The display registers tell the screens apart: the Deck and Trunk lists BG0CNT `0x0F04` BG1CNT `0x1F0D` (DISPCNT `0x7E00`; `0xBF00`, with the sprite window, while the card's popup is up over the list), the Details `0x0F04` `0x1D81` (DISPCNT `0x0E00`). START's menu BG0CNT `0x1C09` (DISPCNT `0x3C00`; its Status `0x6C00`), walking about (a room, the town) BG0CNT `0x1D0C`, the duel's field `0x0F44` `0x5D09` BG2CNT `0x9B02` (DISPCNT `0x3600`; `0x7600` with its B popup up), a card's Details from the duel `0x0F44` `0x1D81` (DISPCNT `0x0E00`): The Sacred Cards' values. The duel's cursor is four palette 10 sprites (tiles 384 on). The Details' fixed pixels: the grey `5A5A5A` left of the card, the Type and Summon labels' bars (`4AA5A5`, `398CAD`), the dark blue `001039` right of the Type label, the title bar's right end `005A7B`.
- The lists' cursor: its place in the list, a halfword, with the list's last index the halfword after it (USA and Europe `0x02021AB4`, Japan `0x0201F5D4`; `tools/romxref.py` and peeks).
- The Details' text: four lines a page; DOWN turns to the next page (▲ at the first line's end then, ▽ at the last line's while there's more); the ▽ is on BG2 (the text), the panel behind it on BG3.
- The Sacred Cards and Reshef of Destruction (its sequel) are one engine: the same screens and list structure (only its address moves). The profile is The Sacred Cards' ([yu-gi-oh-the-sacred-cards.md](yu-gi-oh-the-sacred-cards.md)) with Reshef's addresses.

## Known issues


- In a duel, the cursor on an empty square keeps the last card's Details up (no Details open there).
- The title's lettering is painted on the title picture, so the logo is cut out by a mask made from the USA release's (`tools/make_logo_masks.py`, rsd: RSD): what YU-GI-OH!'s yellow outline shuts in; RESHEF OF DESTRUCTION by the title picture's palette indices near what its white outline shuts in (the picture is one 256-colour layer, BG3: the letters, their outline and flames use indices 160 and up, the picture behind them lower ones; `tools/bg8_index.py` makes the index picture, RSDI). Europe's title is darker in its yellow at that frame, the lettering in the same place: the same mask.

## Not covered yet

- Japan's duels and walking about (no state of either): the same registers are expected.
- The shops' card lists, and the cards won after a duel, if they have Details.
- The Early Days Collection re-releases (no dump in the fixtures).

## For the merge

Changelog line (New games):

- Yu-Gi-Oh! Reshef of Destruction (Yu-Gi-Oh! Duel Monsters 8: Hametsu no Daijashin in Japan): the Details of the card under the cursor in duels and in the Deck and Trunk, every page of its text in turn; the Status while walking about.

Wiki section (Supported games):

### Yu-Gi-Oh! Reshef of Destruction

In START's Deck and Trunk, the second screen shows the Details of the card under your cursor (its picture, Type, Summon, Cost and text), as the game draws it. In a duel, it shows the Details of the card under the duel's cursor. Walking about, it shows your Status. A card's text with more than one page turns its pages every few seconds (or with the toggle button, when it's on). Everywhere else it shows the logo. USA, Europe and Japan (Yu-Gi-Oh! Duel Monsters 8: Hametsu no Daijashin).
