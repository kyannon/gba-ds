# MOTHER 1+2

| | |
|---|---|
| Releases | `A2UJ` Japan only: MOTHER (EarthBound Beginnings) and MOTHER 2 (EarthBound) on one cartridge, played in English with a fan translation, a mod of it |
| Dumps | `A2UJ` cartridge `0a44569c` (tested) |
| Mods | `A2UJ` English v1.01 (fan translation by Jeffman and Tomato) `7b1ff152` (tested) |
| Profile | `src/profiles.c`: the `A2UJ` entry (the compilation's menus and MOTHER 2: the logo) and its `pick`, which switches to the `A2U1` variant while MOTHER runs (`m1_compose`) |
| Tests | `tests/regress/mother-1-2.json` (`tools/regress.py mother-1-2`) |
| Toggle | `pages`: the party's members on MOTHER's Status (M12-5); `views`, `ONPRESS`: MOTHER's map (M12-4) and its Status (M12-5), the one the game doesn't show · GEN-14 |
| Status | in progress (branch `game/mother-1-2`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mother-1-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

The cartridge holds two games, picked on its "Which game?" screen (UP / DOWN between the cartridges): MOTHER, the Famicom game, and MOTHER 2, the Super Famicom one. Each runs its own code with its own memory; which one is running is told by where the interrupt handler is (MOTHER copies its own to 0x03000C70; the menus and MOTHER 2 run theirs from 0x03001310). The fan translation (v1.01, Jeffman and Tomato, an IPS for the Japanese ROM) translates MOTHER fully and MOTHER 2 only in its menus, so this file is mostly about MOTHER; MOTHER 2 is played in Japanese, and for now it only needs to play as it should (the owner's scope, Nov 29, 2026).

## Why these screens

Asked what MOTHER would have put on a second GBA screen: the two things a player keeps opening while walking about are the map (START, where the area is on it: outdoors from Podunk to Reindeer, Halloween and so on) and the Status (B or SELECT: a party member's level, HP and PP, stats, PSI, equipment and the melodies found). Both are the game's own screens, opened on the hidden copy and taken as they are, with their prompts left out: the same pair, map where there is one and the party's Status elsewhere, as MOTHER 3's (mother-3.md). The command menu's party window (A) shows only HP, PP, level and experience, all on the Status too. In a battle, the HP and PP rolling down are on the game screen, and acting before they reach zero is the game, so the second screen shows the logo (as MOTHER 3's battles).

MOTHER 2 shows the logo for now: its menus and Status are in Japanese even in the translation, and the owner asked only that it play as it should. Its Status (つよさ: one member's stats with the whole party's HP and PP boxes below) would be the screen to add later, as MOTHER's.

## Rules

**M12-1. Logo.** The logo is the compilation's title: its MOTHER 1+2 lettering with the globe, which the title paints into its red background on one layer (`logoMaskM12`: every pixel but the red, its darker edge and the dark reds where the lettering blends into it), without the ©2003 Nintendo line or the ® (red on red, nothing left of it once the red is gone). The title comes up by itself in the Japanese game (about frame 240, before the game picker); the translation's own title card waits for A first. The lettering is black, as on the title: on the idle screen's grey (GEN-1) it reads as a dark shape around the globe and the gold 1+2. The same logo in both games and in both versions.

**M12-2. The compilation's menus.** On the title, the "Which game?" screen and the translation's title card, the second screen shows the logo, and no captures are tried there.

**M12-3. MOTHER 2.** While MOTHER 2 runs (its intro, title, file screens and the game itself), the second screen shows the logo and no captures are tried: the game plays as on a GBA.

**M12-4. MOTHER: the map.** Walking about where START opens MOTHER's map (outdoors where the game has it: told by the byte the game itself checks, 0x030007F8, being 1 or 2; elsewhere START says "This location is not on the map."), the second screen shows the map, opened on the hidden copy: the whole screen as the game draws it (its towns' names, the train lines, the compass), at its frame with the party's marker (the green arrow, which blinks) shown. Taken again at every refresh, so the marker follows the party, and at once on entering another area (the byte above or the music changing).

**M12-5. MOTHER: the Status where there's no map.** Walking about anywhere else (indoors, caves, the areas the map doesn't cover), the second screen shows the Status (B on the hidden copy): the name box and the Status, PSI, Equipment and Melodies windows as the game draws them, on black (the field and the party, which show round the windows on the game screen, left out), without the name box's blinking cursor (blank there, as in its other blinking frames) and without the arrow before PSI that turns its list (a prompt: the window's top edge there, as before Status). It turns through the party, one member every 5 seconds (DOWN on the hidden copy), back to the first. A guest following the party who has no Status (Pippi, early on) gets no page: DOWN leaves the Status as it is, so the pages end there.

**M12-6. MOTHER: a menu or the map open in the game.** With the Status, the command menu (A) or the map open in the game, the second screen shows what it would walking about there (M12-4, M12-5): the hidden copy closes it first (B).

**M12-7. MOTHER: last picture stays.** In a conversation (talking, checking, the phone), a shop, a sub-menu of the command menu (Goods, PSI...), between areas and anywhere else none of the screens of M12-6 is up, the last picture stays; before the first, the logo. (B would carry a conversation on, so the hidden copy doesn't press it there.)

**M12-8. MOTHER: battles.** In a battle, from its first frame (the enemy appearing) to its end, the second screen shows the logo and no pictures are taken; walking about again, the map or the Status comes back. Told by the battle's own vertical-blank routine being set (0x03003494, the disassembly's `v_blank_fnc`: 0 outside a battle).

**M12-9. Game screen untouched.** Nothing leaves the game screen.

**M12-10. MOTHER: the toggle.** With the toggle on (GEN-14), where the map is shown (M12-4) a press shows the Status instead (taken on the press, M12-5) and turns its pages; after the last page, the map again. Where there's no map, a press turns the Status's page.

**M12-11. The English translation.** On the fan translation (v1.01, as a patched ROM or its IPS on the Japanese ROM, GEN-9), M12-1 to M12-10 hold as they are: the same addresses, screens and tiles; MOTHER's Status in English ("Status", "Level", "Offense", "Melodies"...). Its title card (M12-2) comes before the Nintendo logo and the title. Names from a save made on the Japanese game show as boxes in the translation (its font has no kana): the game's own drawing.

**M12-12. Switching games.** The second screen is set up again whenever the game running changes (MOTHER picked, or the compilation started again: MOTHER 2 and the menus are the compilation's own profile, M12-2, M12-3): it shows the logo until the new game's first picture.

## Not covered yet

- **MOTHER 2's own second screen**: none (M12-3), by the owner's scope; its Status (つよさ) would be next.
- **MOTHER's late areas** (Duncan's factory, Ellay, Mt. Itoi, the ending): the cases are in Podunk and Ninten's house, from the owner's saves (one file with a party of three at level 34 to 37, one with a party of one at level 11). The map's other two vertical positions (the game moves its view down for areas further south) and the Status of a party of four are expected to work the same.
- **Teleport, the train and other ways between areas** keep the last picture until walking about again (M12-7): not tried.
- A state loaded while MOTHER's battle is ending (its results) shows the logo until walking about again: expected, not tried.

## How the states were made

All in the harness (`HARNESS_SAVE` with the owner's GameShark saves, converted with `tools/sharkport.py`: `saves/A2UJ-gameshark-17565.sav` and `saves/A2UJ-gameshark-32304.sav` in the fixtures), on the ROM each case uses. The second save opens the game picker on MOTHER (the first on MOTHER 2: the picker remembers the last game); A through the intro to MOTHER's file screen, Continue on file 3 (Ninten's house in Podunk, a party of three): `jp-m1-house.ss`, `en-m1-house.ss`. Out of the house (RIGHT, DOWN + RIGHT through its door, then down the path): `*-m1-podunk.ss`. B, A, L and START from there for the Status, the command menu, the phone and the map. A battle: from Podunk DOWN 120 frames and RIGHT 280 (the encounter area 0x0B by the road east, `gCurrentArea`, 0x03000830), then LEFT + R and RIGHT + R for 24 frames each until a snake (holding R makes the game check for an encounter twice a step). The first save's MOTHER file (a party of one, Lv 11): `en-m1-adam.ss`. MOTHER 2: the first save, its file 2 in Saturn Valley, walked out of the house (`jp-m2-saturn.ss`), and its file 1 in the Cave of the Past (`jp-m2-cave.ss`).

## For the merge

**Changelog line** (New games):

- **MOTHER 1+2** (Japan, and its English fan translation v1.01): in MOTHER, walking about, the second screen shows the game's map where START opens one, with the party's marker, kept up to date as you walk; elsewhere (indoors, caves) the Status screen, a page for each party member every 5 seconds, without its cursor and the arrow beside PSI. Battles, the title and the game picker show the logo; conversations keep the last picture. MOTHER 2 plays with the logo on the second screen for now. Known limitations: the logo's MOTHER lettering is black, so it shows dark on the idle grey (and doesn't show on a black Logo background); MOTHER's later areas haven't been tried.

**Game rulesets index** (`docs/games/README.md`'s table, after MOTHER 3):

| [MOTHER 1+2](mother-1-2.md) | M12 | `A2UJ` |

**Wiki** (`wiki/Supported-games.md`):

Table row:

| MOTHER 1+2 | `A2UJ` (Japan only) | MOTHER: walking about, the map where START opens one, else the Status screen, each party member in turn; MOTHER 2: the logo | English fan translation (v1.01, Jeffman and Tomato) |

Section:

## MOTHER 1+2

Japan only; the English fan translation (v1.01, as a patched ROM or with its IPS in the Patches menu) works the same. The cartridge holds MOTHER and MOTHER 2; the translation translates MOTHER fully and only MOTHER 2's menus.

- **MOTHER**: walking about where START opens the map, the second screen shows the map, with the party's green arrow; elsewhere (indoors, caves) the Status screen, turning through the party every 5 seconds, without its blinking cursor and the arrow beside PSI.
- In MOTHER's battles, on the title, the game picker and MOTHER's own title, the logo; in a conversation, a shop or a menu, the last picture stays.
- **MOTHER 2** plays with the logo on the second screen.
- Known issues: the logo's lettering is black, as on the title, so it shows dark on the idle grey and not at all with the black Logo background. MOTHER's later areas haven't been tried.
