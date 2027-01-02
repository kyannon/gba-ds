# Dragon Ball Z: The Legacy of Goku II

| | |
|---|---|
| Releases | `ALFE` USA · `ALFP` Europe (English, French, German, Spanish, Italian) · `ALFJ` Japan (The Legacy of Goku II International) |
| Dumps | `ALFE` cartridge `204142e1` (tested) · `ALFP` cartridge `20684433` (tested) · `ALFJ` cartridge `b3297d59` (tested) |
| Profile | `src/profiles.c`: the `ALFE` entry (`dbz2_compose`, a logo mask); Europe the `ALFP` variant (its language menu, its area bytes), Japan `ALFJ` (as the USA's) |
| Tests | `tests/regress/dragon-ball-z-legacy-of-goku-2.json` (`tools/regress.py dragon-ball-z-legacy-of-goku-2`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list dragon-ball-z-legacy-of-goku-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward). The model is [The Legacy of Goku](dragon-ball-z-legacy-of-goku.md) (a screen of the game's own, opened on the hidden copy about once a second while walking about; the last picture kept where it can't be opened), but this game has something the first didn't: the Scouter's map of the area you're in (R), which follows you. That's what a two-screen GBA would have shown, so it's the second screen here, with the pause menu's Status page only until you have the Scouter.

## Rules

**DBZ2-1. Logo.** On the title (back there after a Game Over as well: never the last picture), a chapter's card (GOHAN), the file menu (Select Game), the options, the intro and the opening's story text, the second screen shows the logo: DRAGON BALL Z and THE LEGACY OF GOKU II from the title screen, cut out of the picture they're painted on along the lettering's own outlines, black (navy in Japan) round DRAGON BALL Z and red round the rest (none of Goku, the Androids or the sky; not the START / OPTIONS box, the ® and ™, or the copyright line).

**DBZ2-2. The area map.** Walking about, once you have the Scouter, the second screen is the Scouter's map of the area (R) as the game draws it: the scouter frame, the area's shape, your dot and the other marks, centred on you as the game centres it when it opens. It's opened in the background on a silent copy of the game about once a second (and as soon as you're in a new area, GEN-6), so your dot moves as you do; your game is never paused. Its button prompts are left out (DBZ2-8).

**DBZ2-3. The Status page before the Scouter.** Walking about where R doesn't open a map (before the Scouter, from the start of the game until West City), the second screen is the pause menu's Status page (START) instead, as the game draws it: the fighter you're playing, level, HP, EP, STR, POW, END, EXP and NEXT, under the STATUS tab; its button prompts are left out (DBZ2-8). Each refresh tries the map first, so the map takes over as soon as you have the Scouter. That holds everywhere you walk about and in every fight: it's always the fighter you're playing now (until Jan 1, 2027, in places the game draws with one layer fewer, Capsule Corporation or Cell's island, no new page was taken, and Vegeta's stayed up while you fought as Trunks).

**DBZ2-4. The HUD stays.** The HP and EP bars, the attack icon and the Super Saiyan bar stay on the game screen, where the game draws them. (Unlike The Legacy of Goku, neither the map nor the Status page has a free place for them, and the Status page shows the same figures.)

**DBZ2-5. Elsewhere, the last picture.** In a conversation, at a save point's menu (Save / Switch Characters), in the game's own pause menu, map, Dragon Radar or any other screen of its own, and wherever neither R nor START opens anything (a scene played on the field), the second screen keeps the last picture; before the first, the logo. Nothing is tried on the hidden copy in a conversation, a scene or under a text box (the game's own HUD away, or a box over it), so the picture is a new one as soon as you're walking about again (from Dec 30, 2026; it could take eight seconds, with Trunks' Status page up for Gohan's first steps). A scene in another part of the world than the picture's (Goku's home after the future, the dream you fall into when you're beaten) has the logo, from the fade between the two on. So does Goku's fall from the Lookout after the farewells, from the moment the Lookout leaves the screen (the owner's choice, Jan 1, 2027). On the moon neither R nor START opens anything, so the logo stays while you're there.

**DBZ2-6. Flying.** Flying over the world (after reading a World Map sign), the small map of the world at the game screen's top right (its outline, your arrow and the places' marks) moves to the second screen, twice as big and in the middle, over a dimmed, still piece of the sky the game shows as the flight begins (its blue and clouds, scaled up to fill the screen: GEN-29; until v1.9.6 a plain dark background); the game screen goes on without it, the haze over the horizon below it as the game draws it. The map of the area you left is forgotten: landing in an area brings that area's map. (An exception to the second screen being drawn at the game's size, as the racing games' course maps are: the small map is hard to read at its own size.) The world map's frame is grown from what's drawn: if your arrow goes past the outline's edge, the picture moves a few pixels to stay in the middle.

**DBZ2-7. One screen.** With one screen, the game plays as it is.

**DBZ2-8. No button prompts.** The second screen can't be scrolled or paged, so the prompts for doing that are left out: on the area map, the four blinking arrows round its edge (the d-pad scrolls it) and the L and R buttons in the scouter frame's top corners (painted the frame's own dark green; its bright lines stay as they are, so a line can stop short there); on the Status page, the arrows in its top corners and in the panel's left side (painted the panel's own blue), and the L JOURNAL and ITEMS R tabs either side of STATUS (the stars behind them instead; STATUS and its orange line stay, the line drawn whole where the L and R icons covered its ends, from its own pixels beside them).

**DBZ2-9. Every fade, to black and to white.** Whenever the game screen fades, the second screen does the same, step for step, whatever it shows (the area map, the Status page, the logo, the small world map): to black and back at a door, going in and out of the pause menu, between scenes and when you're beaten; to white and back at an explosion, a flash, a change of time or a dream. When the white stays with words over it ("Present day Earth..."), the second screen stays white, and goes from white to black with it. White is judged by what the game screen shows: when a bright scene is all white, so is the second screen (from Jan 1, 2027: as Shenron came it was still half a second behind, and in Gohan's last struggle with Cell the map never went white). (The owner's rule, Dec 30, 2026, from a session of theirs; other games' maps stay lit at a door.)

## Not covered yet

Tried in the USA release with a save at the Northern Mountains (Gohan at level 39, all five fighters), a new game's first area (Trunks, before the Scouter), the debug menu's Map Test in zones 1 to 14 (area 1), a conversation, a save point's menu, the pause menu, the Scouter's map and Dragon Radar, and flying from the Northern Wastelands; the European and Japanese releases from a new game's first area. In the USA release also the whole story, from a recorded run (asdq's, 1 h 25 min, Jan 1, 2027; every boss, the credits, and the scenes after them). That run leaves out Hercule, the Golden Capsules, and most other optional things, so those aren't tried.

## Facts found so far (for sessions)

| What | Where / value (USA; Japan the same) |
|---|---|
| Walking about | DISPCNT `0x1F40`, or with BG0, BG1 or BG2 off by area (`0x1E40` Capsule Corporation, `0x1D40` Cell's island, `0x1C40`: a tenth of the recorded run); BG0CNT `0x1C83` or `0x1C81` by area; conversations and the save point's menu too (boxes on BG0 / BG1) |
| Zone, area | `0x03002080` (zone, 0 on the title, file menu and intro), `0x03002081` (area: 0 there; flying, zone 6 area 99, but zone 4 has a real area 99, a forest); Europe `0x03000F0C` / `0x03000F0D` |
| The camera | its top row `0x030010A0` (two bytes; Europe `0x03000F40`). At the Lookout (zone 9, area 1) 756 at most in play, 756 to 864 as Goku falls |
| The Scouter's map (R) | DISPCNT `0x1D40` (as some areas) with BLDCNT `0x3F5F` (no area's), BLDALPHA counts `0x0000` to `0x0010` as it fades in (settled about 37 frames after R); BG0 the frame, BG2 the area; the marks and the frame's arrows and readouts sprites (palette 0); R again: the whole world; B closes it |
| Its scroll arrows | sprites at 4,72 and 228,72 (8x16) and 112,4 and 112,148 (16x8), priority 0, palette 0 |
| Pause menu (START) | DISPCNT `0x0E00`; opens on Status (tabs Journal, Status, Items, Options with L / R); BG1 the tab bar and L / R arrows, BG2 the panel and text, BG3 the stars; B closes it |
| HUD | three sprites (OAM 0-2) at 8,8 / 40,8 / 56,8, priority 0, palette 0, tiles moving by area; gone in conversations |
| SELECT | the Dragon Radar |
| L / B | the attack (icon at the HUD's right) / Super Saiyan |
| Flying | DISPCNT `0x1741` (mode 1), the world in perspective with an inset map at the top right: its outline BG0 rows 4-49, x 168-230 (blended, BLDCNT `0x1641`, BLDALPHA `0x1006`), BG0's haze over the horizon from row 56; its marks 8x8 sprites (your arrow, a star, pink dots) |
| Prompts | the map's L and R: BG0 tiles in the frame's top corners (greys with a black outline on the frame's (24, 66, 0)); the Status page's: BG1's corner arrows (x 7-24 and 216-234, rows 9-26) and L / R icons under the tab line's ends, BG2's JOURNAL and ITEMS and its UP / DOWN arrows (x 24-39, rows 36-52 and 100-116, on the panel's (107, 181, 222)) |
| Fades | all 256 of the scenery's colours (and the sprites') scaled to black or raised to white, no BLDY; a plain screen (the white, or black going grey) is all of them the same, the text box's own (sprite) colours as they are. The pause menu and the title come up with BLDY |
| Walking about, in control | the HUD's first sprite (32x16, at 8,8) up; gone in conversations and scenes, or after a text box's sprites (256-colour, scaled as it opens) in the list |
| Title | DISPCNT `0x0C00` (after a Game Over the area byte is still the last place's), a chapter's card `0x0800`, BG2 alone (the logo painted into the picture); Select Game `0x1E40`; intro `0x0800` |
| Debug menu | hold START on the title with `0x0202B32D` = 2 (Japan `0x0202B371`); Map Test's Zone / Area / Variation (rows 3-5) and A: a field with every fighter |
| A save point's menu | START there is Save (harmless on the hidden copy, which has no battery save) |
