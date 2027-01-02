# Banjo-Kazooie: Grunty's Revenge

| | |
|---|---|
| Releases | `BKZE` USA and Europe (English) · `BKZX` Europe (English, French, German) · `BKZI` Italy (La Vendetta di Grunty) · `BKZS` Spain (La Venganza de Grunty) |
| Dumps | `BKZE` cartridge `dfb5aba3` (tested) · `BKZX` cartridge `fb4f38e2` (tested) · `BKZI` cartridge `67ad698f` (tested) · `BKZS` cartridge `32544634` (tested) |
| Profile | `src/profiles.c`: the `BKZE` entry and `bk_compose`; variants `BKZX`, `BKZI`, `BKZS` |
| Tests | `tests/regress/banjo-kazooie-gruntys-revenge.json` (`tools/regress.py banjo-kazooie-gruntys-revenge`) |
| Toggle | `pages`: the health page and the totals page (BK-2) · GEN-14 |
| Status | supported (merged into dev Nov 16, 2026, for v1.5.5) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list banjo-kazooie-gruntys-revenge`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## What the game has, and what the second screen is for

The game has no map. Its own status screen is the pause screen (START): Banjo's health (the honeycombs) and the notes along the top, the eggs of each kind, the gold feathers and the Hollow Honeycombs down the left, the Jiggies, Jinjos, the rest of the collected things down the right, and the pause menu (Continue, Totals, Options, Save) in the middle. Its Totals page is the goal list for the world Banjo is in: the world's name, then what's been found there out of what there is (Hollow Honeycombs, notes, Jiggies, Jinjos, Mumbo Totems, the world's own things: Cliff Farm's chicks...). Both are what a two-screen version of the game would keep up beside the play: the second screen shows them in turn, kept up to date, so the player never has to pause to look.

## Rules

**BK-1. Logo.** The logo is the title's lettering (Banjo-Kazooie and its ®, and the subtitle under it, as the release writes it: Grunty's Revenge, La Vendetta di Grunty, La Venganza de Grunty), without the scene behind it or Press Start (nor a stray pixel far below Italy's). Europe's English, French and German release has the English lettering (its title is in the language chosen, and English is the first).

**BK-2. Status, two pages, the health bar held still.** While Banjo is about in Spiral Mountain or a world, the second screen shows two pages in turn, five seconds each, opened on the hidden copy and kept up to date about once a second, both over the area Banjo is in (without him or anything else that moves), in greyscale at two fifths of its brightness, held still and taken again in another area (BK-3, GEN-29):
- the **pause screen**, as the game draws it, without its menu: the rows of Continue, Totals, Options and Save and the Jiggy beside each are left out (they're the game's choice to make, on the game screen), leaving the health bar and the notes along the top, the eggs, feathers and Hollow Honeycombs down the left and the Jiggies, Jinjos and the rest down the right;
- the **Totals page** of the world Banjo is in (the game opens Totals on it), everything it shows, the world's name moved (BK-6), with the pause screen's **health bar** (Banjo's head and his honeycombs) in its place, at the top left in the same place as on the other page, so it stays still as the pages turn.

Everything on both pages sits ten rows lower than the game has it: the lowest counter ends one pixel above the bottom of the screen, and the rows that frees at the top are the area's name's (BK-6; the owner's layout, Dec 24, 2026).

Both have the game's own pieces only, with the area in grey behind. As in the game, what hasn't been found yet isn't there (on a new game the pause screen has only the health, and Spiral Mountain's Totals nothing yet, so its page is the health bar alone). The owner's choices: the pause screen holds the most (everything carried and collected), the Totals page what's left to find in this world, and together they're the summary; the health bar held in one place on both. Two of the game's own windows placed together, the menu and the name left out, nothing redrawn: no exception to the philosophy's rules.

*Jumping:* mid-jump changes nothing on the second screen (the first test build put the logo up for each jump: the byte it took for "Banjo is about", 0x0200030C, is 0 while he's in the air).

**BK-3. Following Banjo.** When Banjo goes into another area (Spiral Mountain to Cliff Farm, one of a world's areas to another), a new status picture is taken at once (GEN-6), so the Totals page is the new world's.

**BK-4. Logo elsewhere, the last pictures in scenes.** The second screen shows the logo before the first status picture and away from play: at the title, on the file screen, in the opening story and its scenes (the game's own story text and the scenes before Bozzeye), and through the credits and their slide (until Jan 2, 2027, the last pictures stayed through them). Where Banjo is about but the pause screen won't open (a conversation, a scene in play), the second screen keeps its last pictures. After a scene (Bozzeye teaching a move: Pack Whack...), the pictures go on as before (the first test build stopped taking them there for good: the word it took for "paused", 0x02000318, isn't 0 again after it).

**BK-5. The game's own pause screen.** The pause screen opened in the game, and its pages (Totals, Options, Save), stay on the game screen as the game draws them; the second screen keeps its last pictures meanwhile.

**BK-6. The area's name.** Coming into Spiral Mountain, a world or a place inside one that has a name of its own (Spiral Rise), the game puts that name in orange over the foot of the game screen for about two seconds. It leaves the game screen: the second screen has it on both pages, at the top centre above the health bar and the notes, from its first pictures of the area, and holds it there until Banjo comes into another area (the owner's choice, Dec 24, 2026). In an area the game gives no name, it's the world's, as below. A state loaded later on, with the name long gone, has the name the Totals page gives the same world, in white, until the next one is entered; a state saved with this rule in place keeps the orange one. Only the name is taken and only the name leaves the game screen (until Jan 2, 2027, other things in its colors near the foot of the screen were taken for it: bits of eggs and feathers stood where the name should, and the orange words in what people say were missing from the game screen). In an area whose own background color shows behind it (Grunty Industries, Monster Manor), it has nothing but black around it, and it's in its full color even where the game is fading it in or out as the picture is taken.

## How it was checked

The owner's two 100% saves (USA, BKZE; Europe, BKZX, played in French) and new games in every release, played from power-on to the first free moment after Bozzeye (USA, Italy, Spain, Europe in German). Spiral Rise, Spiral Mountain and Cliff Farm's first area were reached by walking. The addresses (the same in every release but the pause byte), checked on 65 moments of play (walking, jumping, attacking, after the Pack Whack scene, in five places) against 15 paused and 32 at the title and in the story, and frame by frame through jumps and the walk into Cliff Farm: the word at 0x02000188 points into EWRAM (0x02xxxxxx) wherever Banjo is about and is 0 at the title, the file screen and the opening story; 0x0203F4D8 (0x0203F4DC in the Europe, Italy and Spain releases, found with tools/romxref.py and checked in each) is 1 from the frame START is pressed while the pause screen and its pages are up, else 0; 0x02000004 is the area.

## Not covered yet

- A recorded run of the USA's release (g0goTBC's, 100%, 58 minutes) was looked at on both screens from power-on to the credits (Jan 2, 2027): every world, the slides, the fishing games, Battle Boats, Snowy Sleds, Mumbo's transformations, underwater, the egg aiming view, the bosses, and Gruntilda's quiz. The status pages are taken in the slides and the transformations as anywhere; in the boats, the sleds, and the quiz the last pictures stay. Europe, Italy, and Spain: the same addresses, their later worlds not played.
- The HUD the game puts up during play (the health as Banjo is hurt, the notes and Jiggies as he picks them up, the egg list on R) stays on the game screen.
