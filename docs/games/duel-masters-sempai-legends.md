# Duel Masters: Sempai Legends

| | |
|---|---|
| Releases | `AA9E` USA · `AA9P` Europe (English, French, German, Spanish, Italian) |
| Dumps | `AA9E` cartridge `1ce344ca` (tested) · `AA9P` cartridge `2fff9ba9` (tested) |
| Profile | `src/profiles.c`: the `AA9E` and `AA9P` entries (`dms_compose_us`, `dms_virt_us`, `dms_compose_eu`, `dms_virt_eu`) |
| Tests | `tests/regress/duel-masters-sempai-legends.json` (`tools/regress.py duel-masters-sempai-legends`) |
| Toggle | `none`: the second screen shows one picture at a time, with no pages or other view |
| Status | in progress on `game/duel-masters-sempai-legends`: Deck Management, duels, Map & Objective and the logo |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list duel-masters-sempai-legends`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Duel Masters is a card game, and the game shows a card small: Deck Management's list has a card's cost, type, picture, race and power beside the list of names, and a duel's board only its cost and power, with its name in a bar under them; everything else about it (its text, its civilization's colours, its rarity) is on **Card Detail**, a full page the game opens with SELECT, in Deck Management and in a duel alike. A two-screen GBA would have kept that page up beside the list, as Duel Masters: Kaijudo Showdown's second screen does with its own Card Details page, so the same approach is used here (Philosophy, 1 and 3: a screen the game already draws, opened on the hidden copy and captured).

- **Nothing to act on (Philosophy, 2).** Card Detail has a "B Exit" prompt at its bottom left; it's left out of the second screen, where B does nothing. Everything else on the page is information.
- **Nothing twice (Philosophy, 2).** With Card Detail open on the game screen, the second screen keeps the card it already had instead of showing the page again.
- **Only the game's own art (Philosophy, 4).** The page is the game's, as it draws it (a civilization's own background and all); nothing is drawn for it. No exception to the Philosophy page is needed.
- **Where you are, in the overworld (Philosophy, 1 and 3).** The game's START menu has **Map & Objective**: the area's map with your marker, the place's name and picture, and the current objective. That's what a second screen would have kept up while walking around, so it's opened on the hidden copy and captured, without its "B Exit" prompt and with the marker held still (the game flashes a red outline round it to catch the eye on the page; on a screen that's always up it would only draw a look, Philosophy 2).
- **When unsure, show less.** Where SELECT opens nothing (a message box over the list), the last card stays rather than guessing.

## Rules

**DMSL-1. Card Detail in Deck Management.** In Deck Management's card list (the deck or the trunk, whichever side the cursor is on), the second screen shows the Card Detail page of the card under the cursor, the whole screen at the game screen's size, as the game draws it: the card's cost, name and race, its text, its type, power and rarity, and its picture, on its civilization's background; without the "B Exit" prompt. A card whose text is too long for its box shows the box's first part, without the page's "Scroll Text" prompt and the box's arrow. It's opened on the hidden copy (SELECT, the list's own "Card Detail"), taken once the page has faded in and held still, as soon as the cursor has stopped on another card, and again about once a second while it stays.

**DMSL-2. The last card stays.** In the card list, while SELECT opens nothing on the hidden copy (a message over the list: "All copies of this card are in your deck.", "You must have 40 cards in your deck to play."), or while the game has Card Detail open itself (the second screen already shows that card), the last Card Detail stays; before the first, the logo. In a duel, on your turn, the same: while no card of yours is under the cursor ("Press R to end your turn.", an attack or a shield breaking, the arena view on L, the START menu and its surrender question), the last card stays; a duel started from the village shows the logo until the first card.

**DMSL-3. Logo elsewhere.** Everywhere else (the title, the language choice, the name entry and deck choice, a challenger's "Duel / Run" question, the coin flip before a duel, the opponent's turn in a duel (from the moment R ends yours, its "Opponent's turn" banner included, until your next turn starts: the next card under your cursor then comes as in DMSL-7), the START menu's other pages (Advanced Rules, Stats, Options, Save, Link), the presents' card pages, the title menu after "Quit to main menu"), the second screen shows the logo, idle, and the last picture is forgotten. A duel's end, back in the village, brings Map & Objective (DMSL-8).

**DMSL-4. Logo.** The logo is the title screen's DUEL MASTERS lettering with its silver dragon and the SEMPAI LEGENDS line under it (the title's BG1 and BG2 layers and the subtitle's sprites), without the sun and the tunnel behind them, the ring of sparkles, the menu and PRESS START.

**DMSL-5. Game screen untouched.** Nothing leaves the game screen.

**DMSL-7. Card Detail in a duel.** In a duel, on your turn, when a card is under your cursor (in your hand while choosing a card for your mana or to summon, and anywhere else the board's name bar names it and SELECT opens it), the second screen shows its Card Detail page as in DMSL-1: the game's own page (SELECT on the hidden copy), without its prompts, taken as soon as the cursor has stopped on another card (the name in the board's bar changes), and again about once a second while it stays. The coin flip before a duel is not part of it (DMSL-3).

**DMSL-8. Map & Objective in the overworld.** Walking around (in the village, indoors, anywhere you can move and open the START menu) and with the START menu open, the second screen shows the game's own Map & Objective page, the whole screen at the game screen's size: the area's map with your marker, the place's name and picture, the title line and the objective along the bottom; without the "B Exit" prompt, and with the marker shown plain (its flashing red outline left out). It's opened on the hidden copy (START, the menu's cursor moved up to Map & Objective, A), taken once the page is up, and again about once a second, so a new objective or a new place comes within a second or two. While a conversation or a message is up, or the game has Map & Objective open itself, the last picture stays; leaving Deck Management for the START menu brings the map back in place of the card.

**DMSL-6. Europe.** The European release (English, French, German, Spanish, Italian: the language is picked before the title) follows the same rules; its logo is the same lettering.

## Facts about the game

- The developer is Mistic Software (not Kaijudo Showdown's), so nothing of Kaijudo Showdown's profile carries over: the display registers (BG0CNT to BG3CNT) are `0x1F03 0x1E02 0x1D01 0x1C00` on every menu screen alike, and can't tell them apart.
- The game's own state tells the screens apart: a screen byte (USA `0x030035A8`, Europe `0x030034F8`) and a mode byte (USA `0x03002090`, Europe `0x030020C8`: `tools/romxref.py`). The card list is screen 1 with mode 5, Card Detail (from the list, or a present's card page in the story) screen `0x0A` with mode `0x11` (`0x0C` for a card whose text scrolls), the START menu 12 with mode 5, Map & Objective 4 with mode `0x21`, the overworld 0 or 2 with mode 4, the title 2 with mode 4 (USA) or 5 (Europe).
- In the card list SELECT opens Card Detail (a page that fades in over about 100 frames), A moves the card between the deck and the trunk, LEFT and RIGHT change sides (the deck's and the trunk's panels swap places), B leaves. The list doesn't take a press for its first few frames after a state is loaded.
- Card Detail is a BG page with its text and the card's picture as sprites; the "B Exit" prompt is one 32x8 sprite at (4, 148), on a black band along the bottom, and a long text's "Scroll Text" prompt three more sprites along the band's right (from x 154), with an 8x8 arrow at (230, 110).
- Between the list and Card Detail, both bytes pass through other values for a few frames (mode 7, 0 and `0x13`; while A moves a card, screen 1 with mode 4), the overworld's among them for a frame: "elsewhere" (DMSL-3) is also checked to be neither dark nor on the list's black bands.
- A duel is told by a byte that is 0 from the board's first frame to its last and 1 everywhere else (the coin flip, the village, menus, the title): USA `0x03000D31`, Europe `0x03000D59` (`tools/romxref.py`). In a duel the screen and mode bytes mean other things: the board in its phases is screen 3, 4 or 5 (with modes 5, `0x11`, `0x14`), the START menu (Options / Surrender) `0x0C` with mode `0x11` (as a long Card Detail), the surrender question `0x0F`, the arena view (L) 1 with mode `0x14`. The coin flip is screen 1 or 4 with mode 5, like the card list: it's told from the list by the list's black bands and not being a fade. Whose turn it is: USA `0x03001810`, Europe `0x03001838` (`tools/romxref.py`; the `.cht` file's "Your Turn" code writes 0 there), 0 on your turn and 1 on the opponent's, set as soon as R ends your turn and cleared as yours starts (before its banner).
- In a duel SELECT opens Card Detail for the card under the cursor (the mana phase's and the summoning's choice of a card in the hand), the same page as Deck Management's; with no cursor on a card ("Press R to end your turn.") it does nothing. The board's name bar (y 132 to 142) names the card under the cursor; the cursor's frame blinks, the bar doesn't. START opens Options / Surrender, L the arena view, R ends the turn.
- Map & Objective is the START menu's first item (12 with mode 5 for the menu; the page 4 with mode `0x21`). The menu keeps its cursor between openings (Tutorial, greyed, is skipped): the cursor's index is at USA `0x03001084`, Europe `0x030010AC` (`tools/romxref.py`), 0 on Map & Objective. The page is up about 10 frames after A and fades in over a few frames outdoors, more than a second indoors (taken once its left panel has stopped brightening); its title, place name and objective are sprites, "B Exit" a 32x8 sprite at (5, 130), the marker a 16x16 sprite of palette 2 and its red outline a second one of palette 3 at the same place, there for 29 frames in every second or so.
- The free overworld is screen 0 with mode 4; a conversation 2 with mode 4 (so is the title as the game starts: nothing has been shown before it, so it stays the logo); the title after "Quit to main menu" 5 with mode 5.
- The player's position in the overworld is in the player's object (X then Y, each pixels times 256, 16 pixels to a tile); the object's place in RAM changes from area to area (`0x0200753C` in the village at first).
- The story: New Game, a name, a starter deck (five civilizations), the birthday morning, then the village (Mapleton Village); the house is locked until friends around the village have given their presents ("Celebrate your birthday at home."). A present opens its card's Card Detail page. The first duel comes after the birthday party (Clark's rules); the Duel Room on the title menu is locked at first, and isn't opened by having every card.

## Known issues

- A card whose text is too long for its box shows only the box's first part (the game scrolls the rest with UP / DOWN).
- After A moves a card and a message comes up over the list ("You must have 40 cards..."), the second screen keeps the card it had, which may no longer be the one under the cursor, until the message is closed.
- In a duel, two copies of the same card side by side have the same name in the bar: moving between them takes no new picture (it's the same card).

## Not covered yet

- Duels: the states are from one early duel (the owner's bug report of Dec 9: Gigaberos's mana phase and the next duel's); the attack phase, blocking, shield triggers and the battle zone's cursor have no state yet (DMSL-7 says what they should show; the cases don't check them).
- Europe in a duel: no state; its duel byte is mapped by `tools/romxref.py` and checked to be 1 outside duels only.
- Europe in French, German, Spanish and Italian: no states (English has them).

## For the merge

Changelog line (New games):

- **Duel Masters: Sempai Legends** (USA, Europe): the Card Detail page of the card under the cursor in duels and in Deck Management, and Map & Objective while walking around, the game's own pages, on the second screen.

Wiki section (`wiki/Supported-games.md`):

### Duel Masters: Sempai Legends

- **Duels and Deck Management:** the second screen shows the Card Detail page of the card under the cursor, the game's own full page with the card's picture, text and power, without its prompts. While no card is under the cursor (the opponent's turn, a message, Card Detail open on the game screen), the last card stays.
- **Walking around:** the second screen shows the game's Map & Objective page: the area's map with your marker, the place and the current objective.
- **Everywhere else:** the logo.
- **Europe:** the same in English (the other languages untested).
