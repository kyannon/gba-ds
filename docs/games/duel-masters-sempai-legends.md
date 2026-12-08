# Duel Masters: Sempai Legends

| | |
|---|---|
| Releases | `AA9E` USA · `AA9P` Europe (English, French, German, Spanish, Italian) |
| Dumps | `AA9E` cartridge `1ce344ca` (tested) · `AA9P` cartridge `2fff9ba9` (tested) |
| Profile | `src/profiles.c`: the `AA9E` and `AA9P` entries (`dms_compose_us`, `dms_virt_us`, `dms_compose_eu`, `dms_virt_eu`) |
| Tests | `tests/regress/duel-masters-sempai-legends.json` (`tools/regress.py duel-masters-sempai-legends`) |
| Toggle | `none`: the second screen shows one picture at a time, with no pages or other view |
| Status | in progress on `game/duel-masters-sempai-legends`: Deck Management and the logo; duels not reached yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list duel-masters-sempai-legends`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Duel Masters is a card game, and the lists show a card small: Deck Management's list has a card's cost, type, picture, race and power beside the list of names, and everything else about it (its text, its civilization's colours, its rarity) is on **Card Detail**, a full page the game opens with SELECT. A two-screen GBA would have kept that page up beside the list, as Duel Masters: Kaijudo Showdown's second screen does with its own Card Details page, so the same approach is used here (Philosophy, 1 and 3: a screen the game already draws, opened on the hidden copy and captured).

- **Nothing to act on (Philosophy, 2).** Card Detail has a "B Exit" prompt at its bottom left; it's left out of the second screen, where B does nothing. Everything else on the page is information.
- **Nothing twice (Philosophy, 2).** With Card Detail open on the game screen, the second screen keeps the card it already had instead of showing the page again.
- **Only the game's own art (Philosophy, 4).** The page is the game's, as it draws it (a civilization's own background and all); nothing is drawn for it. No exception to the Philosophy page is needed.
- **When unsure, show less.** Where SELECT opens nothing (a message box over the list), the last card stays rather than guessing.

## Rules

**DMS-1. Card Detail in Deck Management.** In Deck Management's card list (the deck or the trunk, whichever side the cursor is on), the second screen shows the Card Detail page of the card under the cursor, the whole screen at the game screen's size, as the game draws it: the card's cost, name and race, its text, its type, power and rarity, and its picture, on its civilization's background; without the "B Exit" prompt. A card whose text is too long for its box shows the box's first part, without the page's "Scroll Text" prompt and the box's arrow. It's opened on the hidden copy (SELECT, the list's own "Card Detail"), taken once the page has faded in and held still, as soon as the cursor has stopped on another card, and again about once a second while it stays.

**DMS-2. The last card stays.** In the card list, while SELECT opens nothing on the hidden copy (a message over the list: "All copies of this card are in your deck.", "You must have 40 cards in your deck to play."), or while the game has Card Detail open itself (the second screen already shows that card), the last Card Detail stays; before the first, the logo.

**DMS-3. Logo elsewhere.** Everywhere else (the title, the language choice, the name entry and deck choice, the overworld and its conversations, the START menu and its other pages, the presents' card pages, and for now the duels), the second screen shows the logo, idle, and the last Card Detail is forgotten.

**DMS-4. Logo.** The logo is the title screen's DUEL MASTERS lettering with its silver dragon and the SEMPAI LEGENDS line under it (the title's BG1 and BG2 layers and the subtitle's sprites), without the sun and the tunnel behind them, the ring of sparkles, the menu and PRESS START.

**DMS-5. Game screen untouched.** Nothing leaves the game screen.

**DMS-6. Europe.** The European release (English, French, German, Spanish, Italian: the language is picked before the title) follows the same rules; its logo is the same lettering.

## Facts about the game

- The developer is Mistic Software (not Kaijudo Showdown's), so nothing of Kaijudo Showdown's profile carries over: the display registers (BG0CNT to BG3CNT) are `0x1F03 0x1E02 0x1D01 0x1C00` on every menu screen alike, and can't tell them apart.
- The game's own state tells the screens apart: a screen byte (USA `0x030035A8`, Europe `0x030034F8`) and a mode byte (USA `0x03002090`, Europe `0x030020C8`: `tools/romxref.py`). The card list is screen 1 with mode 5, Card Detail (from the list, or a present's card page in the story) screen `0x0A` with mode `0x11` (`0x0C` for a card whose text scrolls), the START menu 12 with mode 5, Map & Objective 4 with mode `0x21`, the overworld 0 or 2 with mode 4, the title 2 with mode 4 (USA) or 5 (Europe).
- In the card list SELECT opens Card Detail (a page that fades in over about 100 frames), A moves the card between the deck and the trunk, LEFT and RIGHT change sides (the deck's and the trunk's panels swap places), B leaves. The list doesn't take a press for its first few frames after a state is loaded.
- Card Detail is a BG page with its text and the card's picture as sprites; the "B Exit" prompt is one 32x8 sprite at (4, 148), on a black band along the bottom, and a long text's "Scroll Text" prompt three more sprites along the band's right (from x 154), with an 8x8 arrow at (230, 110).
- Between the list and Card Detail, both bytes pass through other values for a few frames (mode 7, 0 and `0x13`; while A moves a card, screen 1 with mode 4), the overworld's among them for a frame: "elsewhere" (DMS-3) is also checked to be neither dark nor on the list's black bands.
- The player's position in the overworld is in the player's object (X then Y, each pixels times 256, 16 pixels to a tile); the object's place in RAM changes from area to area (`0x0200753C` in the village at first).
- The story: New Game, a name, a starter deck (five civilizations), the birthday morning, then the village (Mapleton Village); the house is locked until friends around the village have given their presents ("Celebrate your birthday at home."). A present opens its card's Card Detail page. The first duel comes after the birthday party (Clark's rules); the Duel Room on the title menu is locked at first, and isn't opened by having every card.

## Known issues

- A card whose text is too long for its box shows only the box's first part (the game scrolls the rest with UP / DOWN).
- After A moves a card and a message comes up over the list ("You must have 40 cards..."), the second screen keeps the card it had, which may no longer be the one under the cursor, until the message is closed.
- Duels haven't been reached yet (see "Not covered yet"); until they are, a duel shows the logo (DMS-3).

## Not covered yet

- Duels: no state yet. The owner was asked for a battery save past the first duel, or State Saver states in one.
- Map & Objective in the overworld: proposed (the game's own START page: the area's map, the player's marker, the place and the objective), not built.
- Europe in French, German, Spanish and Italian: no states (English has them).

## For the merge

Changelog line (New games):

- **Duel Masters: Sempai Legends** (USA, Europe): the Card Detail page of the card under the cursor in Deck Management, the game's own page with its picture and text, on the second screen.

Wiki section (`wiki/Supported-games.md`):

### Duel Masters: Sempai Legends

- **Deck Management:** the second screen shows the Card Detail page of the card under the cursor, the game's own full page with the card's picture, text and power, without its "B Exit" prompt. With a message over the list, or with Card Detail open on the game screen, the last card stays.
- **Everywhere else:** the logo.
- **Europe:** the same in English (the other languages untested).
