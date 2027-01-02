# Pokémon Card GB 2: GR Dan Sanjou!

| | |
|---|---|
| Releases | `cbav` Japan (Game Boy Color; Japan only) · `cgmp` the same with the English translation already in the ROM file |
| Dumps | `cbav` cartridge `6c933a14` (tested) · `cgmp` none known |
| Mods | `cbav` English translation `d880dfc1` (tested) · `cgmp` English translation `d880dfc1` (tested) |
| Profile | `src/poketcg.inc` (shared with [Pokémon Trading Card Game](pokemon-trading-card-game.md)) and `src/profiles.c`: the `cbav` entry (`tcg2_compose`, `tcg2_virt`); `cgmp` is a variant (`tcg2_eng`) |
| Tests | `tests/regress/pokemon-card-gb-2.json` (`tools/regress.py pokemon-card-gb-2`) |
| Toggle | `pages`: the pages of a card, in turn (TCG2-2) · GEN-14 |
| Status | on its branch, `game/pokemon-tcg` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pokemon-card-gb-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) and the [Game Boy rules](../GAME-BOY.md).

This is the sequel to Pokémon Trading Card Game, on the same engine, and it follows the same rules under its own numbers. The fan translation into English (its title: Pokémon Trading Card Game 2: The Invasion of Team GR!) is supported as the Japanese game is, at the owner's request.

## Rules

**TCG2-1. The card under your cursor.** As TCG-1: in a duel's lists, a booster pack, deck building, a deck's own list, the Mini-Com's card catalogue, and the other card lists, the second screen shows the card page of the card under the cursor.

**TCG2-2. Every page of it.** As TCG-2: the overview, each attack's text, and the Pokédex text take turns, five seconds each. Attack pages with no text are left out.

**TCG2-3. Your Active Pokémon, in the duel's menu.** As TCG-3, with its HP and Energy as they are now.

**TCG2-4. The Attack menu.** As TCG-4: the attack's text first, if it has any, then the card's other pages.

**TCG2-5. Pokémon in play.** As TCG-5: the Pokémon under the cursor in a side's list, and both sides' in In Play Area.

**TCG2-6. The last card stays.** As TCG-6, on your turn while no card is under a cursor.

**TCG2-7. The logo elsewhere.** As TCG-7, the row of card types included. The logo is the title's lettering, without the copyright line and PUSH START: ポケモンカードGB2 and GR団参上! in Japanese, or the translation's own. Most of it is black, so it has a white line one pixel wide round it: the title's background is white (an exception the Philosophy page lists for other logos).

**TCG2-8. The game screen is untouched.** Nothing leaves the game screen.

**TCG2-9. The English translation.** The rules hold the same with the translation, whether it's switched on in GBA DS (the Japanese ROM with `PokemonTCG2-FullTrans.ips` in its patches folder or beside it) or already in the ROM file.

## Addresses

Names from the [pret/poketcg2](https://github.com/pret/poketcg2) disassembly. The facts are as the first game's, at other addresses (`src/poketcg.inc`, `tcg2JP`).

- **A card received** (TCG2-1, as TCG-1): `_ShowReceivedCardScreen`, `6:6D61`; the music's RAM is bank 7 (wCurSongID, `7:D002`). Found in the code, not reached in play.
- **Work RAM from `0xD000`** is the Game Boy Color's bank 1. The lists' cursor is `0xD0E4`, their scroll `0xD0E1`, their cards `0xD122`, and a deck's own cards `0xD266`. Card numbers are two bytes.
- **The translation** makes the ROM 4 MB, so it changes the header (`0x148`) and the game's code when it's in the file. Banks 1 and 6's code is unchanged, and so are the addresses.

## Not covered yet

- **The Card Album, the printer, the Gift Center, the Black Box, and the deck checks:** found in the code, not reached in play.
- **Choosing a card on the opponent's turn** (a new Active Pokémon after a Knock Out): not reached.
- **Link duels:** need a second Game Boy.

## For the merge

Changelog: "**Pokémon Card GB 2: GR Dan Sanjou!** (Game Boy Color, Japan): the same second screen as Pokémon Trading Card Game. The English fan translation works too, with its own logo."

Wiki (the card games' page): Pokémon Card GB 2: GR Dan Sanjou! | Japan | As Pokémon Trading Card Game. In `Romhacks-and-patched-games`: the English translation (PokemonTCG2-FullTrans.ips).

Philosophy page, the exception for outlines round black lettering: add "Pokémon Card GB 2's, with a one-pixel white line, as the title's background is white".
