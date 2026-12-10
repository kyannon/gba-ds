# Duel Masters: Shadow of the Code

| | |
|---|---|
| Releases | `BDUE` USA · `BDUP` Europe (English, French, German, Spanish, Italian) |
| Dumps | `BDUE` cartridge `94d9053d` (tested) · `BDUP` cartridge `9d429f3e` (tested) |
| Toggle | `none`: one picture for each moment (Card Details of one card, or the logo), nothing to turn |
| Profile | `src/profiles.c`: the `BDUE` entry (`dms_compose`, `dms_virt`), with `BDUP` in its codes |
| Tests | `tests/regress/duel-masters-shadow-of-the-code.json` (`tools/regress.py duel-masters-shadow-of-the-code`) |
| Status | side build for testing (USA and Europe); Europe's duels and lists checked in English and Spanish; tested on the device through side build 4 (Dec 10, 2026: every slot, the winning attack and the duel's end) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list duel-masters-shadow-of-the-code`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

This is the sequel to [Duel Masters: Kaijudo Showdown](duel-masters-kaijudo-showdown.md), on the same kind of duel screens: a hand is a row of card backs with a cost and a power on each, the card under the cursor is named in a bar under the row, and everything else about it (its picture, race, text, civilization, rarity) is on **Card Details**, a full screen the game opens with SELECT, in a duel and in the card lists alike. A two-screen GBA would have kept that page up beside the duel, so the second screen does what Kaijudo Showdown's does (Philosophy, 1 and 3: a screen the game already draws, opened on the hidden copy and captured).

- **Nothing to act on (Philosophy, 2).** This game's Card Details has two prompts: "◁ L" and "R ▷" at its top (paging to the next card) and "B Back" at its bottom left ("B Volver" and the like in Europe's other languages). They're left out of the second screen, where those buttons do nothing; the page's frame stays where they were. Everything else on the page is information.
- **Nothing twice (Philosophy, 2).** With Card Details open on the game screen, the second screen keeps the card it already had instead of showing the page again.
- **Only the game's own art (Philosophy, 4).** The page is the game's, as it draws it; nothing is drawn for it. No exception to the Philosophy page is needed.
- **When unsure, show less.** Where SELECT opens nothing (the opponent's turn, a hint box over the duel, the field's scene), the last card stays rather than guessing.

Not done, as in Kaijudo Showdown: the overworld, its town map and START's menu (Stats & Quest, Cool Stuff) show the logo. The town map is a place picker, not a map of where the player is, and nothing there is about a card.

## Rules

**DMS-1. Card Details in a duel.** In a duel, while the player's cursor is on a card (a card in their hand or mana zone, the card being summoned or cast on the Summon/Cast screen, a creature in the battle zone when the game asks for one: a creature to evolve, a creature to attack with), the second screen shows that card's Card Details, the whole screen at the game screen's size, as the game draws it: the card's picture, its type, name and race, its description, power, cost, civilization and rarity; without the "◁ L", "R ▷" and "B Back" prompts. It's opened on the hidden copy (SELECT), taken as soon as the cursor has stopped on another card (in the battle zone too, where the field turns to follow the cursor), and again about once a second while it stays. (Reported on the device, Dec 9, 2026: choosing a creature to evolve, the card didn't show as it should. The owner confirmed the rule (the creature under the cursor); the report's state showed the right creature and a replay followed the cursor, so the fault wasn't reproduced. The second screen now also watches the battle zone's camera and the evolve list's cursor, so a move there is seen at once rather than through the field's pixels.) (Found on the device, Dec 10, 2026: moving down to Rikabu's Screwdriver at the bottom of the battle zone, its card never came. The hand's name bar is drawn in those rows, and GBA DS read them there too, where the creature and the cursor's bracket move every few frames; the captures kept starting over, each called off on the device before it was done. The name bar is now read only while it's up.)

**DMS-2. Card lists.** In a card list (a new booster pack's list, the prize pack's after a duel, Deck Management's list of a deck's cards), the second screen shows the Card Details of the card under the cursor (SELECT on the hidden copy), the same way. Leaving the list (B) for the conversation that follows a prize pack, or anything else that isn't a list, gives the logo (DMS-4). (Found on the device, Dec 8, 2026: after a duel's prize pack, B led to the conversation and the card stayed, because that scene keeps the list's backgrounds; it draws its portraits in another screen mode, which now tells them apart.)

**DMS-3. The last card stays.** On the player's turn in a duel, or in a card list, where SELECT opens nothing (a hint box over the duel, the field's scene as a creature is summoned or attacks), or the game has Card Details open itself (the second screen already shows that card), the last Card Details stays; before the first, the logo. A state GBA DS saved while the game's own Card Details was open on the logo loads on the logo, not with the card from before the load (GEN-7). (Found on the device, Dec 8, 2026: the test state for the game's own page, slot 5, has no GBA DS picture in it, so it kept slot 4's card as such states do; slot 5 is now a state GBA DS saved there.) A duel stays a duel from its first turn to its last: breaking shields, the last one included, changes nothing on the second screen (a player with no shields left still has to be hit once more). (Found on the device, Dec 9, 2026: once the opponent's last shield broke, the second screen went to the logo, as GBA DS had been telling the duel by its music, which changes then.)

**DMS-4. Logo elsewhere.** On the opponent's turn in a duel (from the moment it starts until the player's next turn; the card comes back once the player's cursor is on one again), and out of the duels and the card lists (the coin toss, the title and its menus, the name, difficulty, deck and civilization choices, conversations and cutscenes, the town map, the overworld, START's menu and its pages, Deck Management's choice of deck, the Two Player menu), the second screen shows the logo, idle, and the last Card Details is forgotten. From the winning attack on (the duel's end, its results), the logo too. *By hand:* the winning attack and the duel's end, checked on the device by the owner (Dec 10, 2026, side build 4: the logo once the final attack lands).

**DMS-5. Logo.** The logo is the title screen's DUEL MASTERS lettering with its SHADOW OF THE CODE™ line (the title's BG0 and its subtitle's sprites, palette 15), without the character, the flying cards, the light rays, Europe's language flags and its PRESS START.

**DMS-6. Game screen untouched.** Nothing leaves the game screen.

**DMS-7. Europe.** The European release (English, French, German, Spanish, Italian: the language is picked on the title screen) follows the same rules, with its Card Details in the language picked (the prompts left out in every language); its logo is the same lettering.

## Addresses

The same in both releases (measured in each; `tools/romxref.py` maps the cursor to the same address):

- `0x0200FAF4`: the music playing (each value points to a "GBAMOD30" module header): `0x080EDE6C` a duel's, `0x080FD9C8` a duel's once a player has no shields left, `0x0810468C` the menus' and the card lists', `0x0810BA8C` and `0x08109308` the overworld's areas, `0x08105FDC` a conversation's, `0x080F4F18` the coin toss's, `0x080F1F14` the title's. Not read: it was taken for the game's mode in builds 1 and 2, and a duel's music changes at its last shield.
- A duel is told by its screen: DISPCNT in tile mode 0 with BG0, BG1 and sprites on and BG2, BG3 off (bits 0-2 and 8-11: `0x1340`, `0x3340` with a window), BG0CNT `0x1F82` and BG1CNT `0x1E83` (bases and priority). Read every frame through a whole opponent's turn into the player's, the last shield breaking, Summon/Cast and the battle zone's prompts, in the tutorial, story duels and Europe; no other screen seen has them (the nearest, a conversation, has BG0CNT `0x1F81`).
- The hand's name bar (the card's name, in sprites, on BG1's bar) is up while BG1 shows its lower half: BG1VOFS `0x100` on the hand, Summon/Cast and the opponent's hand; `0` in the battle zone, whose camera pans sideways only (read through two story duels' stretches and the tutorial).
- The battle zone's camera: BG0VOFS, BG1HOFS, BG1VOFS turn to follow the field's cursor and hold still otherwise; with `0x030013EC`, the index of the creature chosen in the list of creatures to evolve (it doesn't move on the attacker's choice, where the camera does), they key the field's cursor.
- `0x03004768`: the hand's cursor, the slot counted from 1.
- `0x03001660`: whose turn it is in a duel, 0 the player's, 1 the opponent's (the cheat file's "Your Turn" writes 0; read in the tutorial's and a story duel's states, both turns).
- DISPCNT: `0x1740` in the card lists (tile mode 0, BG3 off), `0x1F44` in the conversation after a prize pack (bitmap mode 4 for its portraits, BG3 on), `0x1F40` on Card Details. The list is told by mode 0 with BG3 off (bits 0-2 and 11).
- `0x03001609` / `0x03001635`: the player's / the opponent's shields (from the cheat file; GBA DS doesn't read them: nothing on the second screen depends on them).
- BG0CNT to BG2CNT, screen and character bases: Card Details `0x1F04 0x1E05 0x1D02` (BG3CNT `0x1C07`; DISPCNT `0x1F40`), a card list `0x1F01 0x1E02 0x1D03` (BG3CNT `0x1983` in a booster pack's list, `0x1C03` in Deck Management's), a duel `0x1F82 0x1E83 0x1D82 0x1C83`.

## Facts about the game

- Card Details is BG panels in black (the name box BG1, the description, stats and picture boxes BG3) with every word and the card's picture in sprites; its prompts are sprites too: "◁ L" (x 0 and 16) and "R ▷" (x 216 and 232) on row 4, "B Back" (x 3 and 35) on row 144.
- The page stands still once it's up, and the renderer keeps a line nothing has written to since it drew it, so the prompts hidden on the hidden copy only go once every line is drawn again (`dms_compose` writes one word of VRAM back as it is, on the hidden copy). Kaijudo Showdown's page keeps changing, so it never needed that; `emu_hide_sprites` could do it for every game (a change for `dev`).
- SELECT in a duel opens Card Details from the hand, the mana zone and the Summon/Cast screen; under a hint box and in the opponent's turn it does nothing. In a card list SELECT opens it too (R is Help there: "SELECT: See card details").
- The tutorial (the title's Tutorial > Basic Rules) is a duel where the opponent explains each step; START quits it ("Do you really want to quit?"). It asks for set moves (Gatling Skyterror into the mana zone first).
- Play > New Game asks for a name, difficulty, deck mode and civilization, then a cutscene, a booster pack (its card list) and the Arena's lobby; the town map picks where to go. START on the overworld opens the menu: Stats & Quest, Deck Management, Cool Stuff, Options, Save / Quit.
- Two Player (Trade, Battle, Network Stats, Deck Management) needs a link cable and a story started first.
- The first START press is taken only from about frame 900 of the opening; the title is up by about frame 1400 (both releases).

## Known issues

- The story's duels were tried from the owner's states (the player's Summon/Cast and the opponent's turn); the Duel Room hasn't been reached.
- A card that changes under a cursor that hasn't moved shows at the next refresh, about a second later.
- The field's scene (the creatures as figures, while choosing an attacker or a target) wasn't reached with the player's cursor in it; there, the card shows only if SELECT opens it, otherwise the last stays (DMS-3).
- Link battles and trading haven't been tried (they need a second GBA).

## Not covered yet

- Europe in French, German and Italian: no states (English and Spanish have them).
- A duel's last moments (the winning attack, the winner's line): no state; checked by hand on the device (DMS-4). The prize pack after it and the conversation that follows have cases.
- The minigames, Code Notes, House Rules and picture gallery under Cool Stuff: not opened; they aren't a duel's or a card list's screen, so the logo (DMS-4).

## For the merge

Changelog line (New games):

- Duel Masters: Shadow of the Code (USA, Europe): the Card Details of the card under your cursor on the second screen, in a duel and in the card lists, as in Kaijudo Showdown; the logo on the opponent's turn and elsewhere.

Wiki section (`wiki/Supported-games.md`):

### Duel Masters: Shadow of the Code

In a duel, the second screen shows the Card Details of the card your cursor is on (its picture, description, power, cost, civilization and rarity), the game's own page, without its button prompts; it follows the cursor within a moment. The card lists (a new booster pack, Deck Management) do the same. Where there's no card to show on your turn (the tutorial's hints, the field's scene), the last card stays; on the opponent's turn and everywhere else (the overworld, menus, conversations), the logo.

Known issues: link play hasn't been tried; only the tutorial's duel was played for the tests (the story's duels use the same screens).
