What GBA DS is meant to be, and the principles behind what it does and doesn't do. If you've asked for a feature and the answer was no, or wondered why a game's second screen looks the way it does, this is usually why.

## 1. It's a Game Boy Advance with two screens.

GBA DS emulates a device with two 240×160 screens, neither of them touchscreens, as if Nintendo had sold this as a variant of, or an upgrade to, the GBA itself. All the other rules follow from this one.

What this means in practice:

- **The second screen is a GBA screen.** It's a 240×160 picture, scaled up exactly like the game screen, so a pixel is the same size on both screens. Whatever goes there is drawn at the game's own size, apart from HUD pieces drawn 1½ or 2 times as big where that makes a better screen (rule 4). Before v1.4, some games' second screens were larger pictures, which made everything on them look smaller than the game; that was a departure from this rule.
- **Ask what the game would have done.** When deciding what goes on the second screen, the question is: if this game had been made for a two-screen GBA, what would its developers have put there? Usually the answer is something the game already has: the map, a status screen, a goal list, the battle intel.
- **The game itself isn't changed.** The game you're playing runs as it would on a GBA. Its second screen is filled from a hidden second copy of the game, which opens menus there without ever pausing your game, sending it input, or changing its memory. The only changes to the live game screen are taking something off it that now has its own screen (a HUD moved to the second screen, a map the game also draws in a corner), and moving or spacing what stays of its HUD to suit what the second screen now shows (a racing game's place, moved into the corner the course map left).
- **The emulator's own screens are separate.** The game list, pause menu, settings, and update screens belong to GBA DS, not to the imagined console. They have their own look and use the touchscreen (rule 5).

## 2. Function over form.

The second screen gives the player information or context they would otherwise have to find in a pause menu or some other way. GBA DS puts that first, ahead of making anything look prettier or better than it did in the original game.

What this means in practice:

- **Useful beats pretty.** A status screen that shows who acts next, even when it can't show everything (Final Fantasy Tactics Advance's turn order with very long names: the first four only), is better than a nicer-looking screen with less in it, or a slower one. Looking good is welcome when it costs nothing in function: a second screen should look designed (rule 4), but never at the price of what it tells you.
- **Show what matters right now.** The second screen follows what the player is doing: the unit under the cursor in Fire Emblem, the level Mario is standing on. Keeping up quickly is part of the function.
- **Nothing there should make you look twice.** The second screen is for looking at; everything you act on stays on the game screen. So the second screen leaves out anything that looks like it's waiting for a button or like the thing you're controlling: button prompts (a "press A", an arrow to turn a page), the cursor, the character you're moving. Those belong to the hidden copy, not your game. A map's own marker of where you are is information, and stays. What you have to react to stays where the action is: action prompts, a command menu over your character, damage numbers. And nothing is split across the two screens or shown on both: half an animation on each screen, or the same box twice, leaves you wondering which one is real. In Mario & Luigi's battles, the information boxes and meters move over, but the command blocks and action prompts stay, and a level-up stays whole on the game screen.
- **When there's nothing useful, say so plainly.** If there's nothing live to show (a title screen, a cutscene, a menu), the second screen shows the game's logo at half strength so it reads as idle, rather than something stale or invented. If a capture can't be confirmed as correct, the last good picture stays up. Better nothing new than something wrong.
- **No enhancement for its own sake.** No smoothing, recoloring, upscaled art, or animated transitions in what you read (when the game fades its own screen, the second one fades with it; the only other fade belongs to the optional toggle in rule 6, and only happens when you press it). A backdrop behind a HUD (rule 4) is the one picture that may be dimmed, turned to grayscale, scaled smoothly to fill the screen, and faded in with the HUD as a level or race starts, because it sits behind what you read rather than being it. Display options (scaling, shaders such as the LCD grid, overlays) are the player's choice, set in the pause menu, and are applied the same way to both screens. Overlays only ever fill the space around the GBA screens, never what's on them: GBA DS's own is a plain console bezel, as the imagined console would have (rule 1).

## 3. Keep it simple.

GBA games use their layers and limited processing power in complex, clever ways. GBA DS shouldn't spend a lot of processing power untangling all of that, as a full decompilation and recompilation project might. Logic and actions should be simple to test, and should cover as many cases as possible in as few steps as possible.

What this means in practice:

- **Use what the game already does.** The usual approach is to open the game's own menu on the hidden copy and take a picture of it. That's simple, works in every situation the menu can be opened, and gets the game's own drawing for free. Reading a few memory addresses to know when to do it (a "screen is open" flag, the cursor's unit, the room number) is fine. Rebuilding a screen from the game's data is not.
- **Fewer, broader checks.** One check that holds everywhere (the menu's open flag plus a few fixed pixels) is better than many special cases. When a game has an odd situation (a tutorial that blocks the menu, a scene played on the battle map), it's often fine to show the logo there and write it down as a known issue, instead of adding a workaround.
- **Everything has to be testable.** Each game's behavior is written down as a list of plain rules, and checked against saved moments from real play every time something changes. If a behavior can't be described simply and checked that way, it's probably too complicated.
- **Know the cost.** The device has to run the game, the hidden copy, and the drawing at full speed. The pinball games' tall view (two extra copies of the game running every frame) is the most expensive thing GBA DS does, and is about as far as this rule bends.

## 4. Use the original game's aesthetic.

Don't create original UI elements from scratch. Everything drawn on either screen comes directly from the original game's own screens (its pause and status menus, its map, its HUD), with as little changed as possible. Small changes are fine where they make sense, such as removing button prompts that no longer apply.

What this means in practice:

- **Taken from the game, not drawn for it.** Logos are taken from each game's own title screen. Status screens are the game's own, captured from the hidden copy. GBA DS ships no art for any game.
- **Allowed changes are small and mechanical.** These include:
  - hiding sprites that don't belong (a cursor, a button prompt, the player's sprite behind a menu; see rule 2);
  - cropping to the part that matters;
  - moving a block of the game's own HUD into a free spot (Super Mario Advance 2's level name above its status bar);
  - placing two of the game's own windows together when both help (Final Fantasy Tactics Advance's turn order with its Laws below);
  - one window across the whole screen, made of the game's own window edge and background, where the game split its information into small windows only to leave the battle visible (Advance Wars' unit intel, its text and minimap in one frame; Advance Wars 2's battle intel), or the game's own window made as wide as the screen, each of its boxes from its own frame and background (Super Robot Taisen: Original Generation's unit window, its portrait centered in its widened box), or its boxes rebuilt as big as the whole screen from their own frame lines, joints, and background (Super Robot Taisen: Original Generation 2's unit window and Mission screens). The second screen has no battle to keep clear. It's built from tiles the game draws, never drawn for it;
  - turning through a status screen's pages on a timer (Fire Emblem's three pages, every 5 seconds).
- **Not allowed:** text in GBA DS's font on the second screen, new icons, panels, or frames of GBA DS's own design, redrawn or restyled game art, or a layout so rearranged that it no longer reads as the game's own screen.
- **The idle screen:** when the logo is all the second screen shows, it's on dark gray rather than black, and at half strength. That's GBA DS signaling where the screen is and that it's idle, kept to a minimum. Under anything live the logo is at full strength. On OLED screens, where that gray glows against the black around it, the **Logo background** setting makes it black; the logo stays at half strength, so the screen still reads as idle.

### A second screen that looks intentional

The second screen should always look like a screen the game's developers designed for it, not a black space with pieces of the game screen moved or copied onto it. When the HUD, a map, or a window is moved there and would otherwise sit on a mostly empty or incomplete screen, GBA DS fills the rest from the game's own pictures, and is encouraged to.

- **Backdrops, from the game's own pictures.** Behind a HUD or the game's own pieces, the second screen may show:
  - **the whole level, course, or stage, captured**, with the player's character, the other moving sprites, and the HUD left out (Crash Bandicoot Purple's area as it first appears);
  - **part of a screen**: a skybox, the scenery above the horizon, or a single background layer of the game's (the racing games' sky and scenery, Gunstar Super Heroes' pause screen blue);
  - **a pattern repeated from a piece of a gameplay or menu screen**, where the game itself draws a pattern like it behind something (Kurukuru Kururin's world blocks, a pause menu's tiled background, a status screen's checkerboard).
- **A backdrop stays in the background.** It's held still (taken once the place has faded in, and again when the place changes), dimmed so the HUD reads over it, and may be turned to grayscale where its colors would compete with the HUD or the game screen. It never shows anything live: no characters, no moving sprites, nothing you have to react to, and no second view of the action on the game screen. It may be scaled smoothly to fill the screen. Where the game's own screen is black there (a cave, space, a title card's black), black is the backdrop.
- **HUD pieces at 1½ or 2 times their size.** A piece of the HUD moved to the second screen may be drawn larger (twice as big is a GBA pixel to 2×2 of the second screen's, so still the game's own pixels; 1½ times where twice won't fit or would outweigh the rest) when that makes the screen read as one design rather than a few small pieces in a big space: a course map, a radar, a minimap, a gauge, or a row of counters. Pieces are laid out the way the game lays out its own screens: in its corners, rows, and columns, lined up with each other, and may be moved to another corner or edge to make that layout. A piece the game screen keeps can be brought to the second screen too where it belongs with the rest (a reserve item box, a speedometer).
- **One design, not a collage.** A second screen is laid out as a whole: a backdrop and the HUD's pieces, which should look as if they belong together.
- **The logo is for the idle screen.** Under a live HUD the logo is used sparingly: in the middle of a live screen it can still read as a placeholder. Prefer a backdrop and larger pieces, and keep the logo for where nothing live is shown, or where it really is part of the layout.

## 5. No in-game touch.

Touch is only for things the emulator does, such as the pause menu. GBA DS doesn't add touch controls to GBA games.

What this means in practice:

- **Touch belongs to GBA DS.** Tapping opens the pause menu and swiping up brings up the quick bar; the game list, settings, the pause menu, the cheats list, and the quick bar (with its Controls picker, in the games that have one) are all touch controls for GBA DS itself.
- **Nothing on the second screen needs a tap.** Everything the game puts there is to look at. The one thing on it you can tap is the optional toggle button (rule 6), which belongs to GBA DS like the bezel, never reaches the game, and has a hotkey that does the same. Choosing a unit by tapping it, tapping a map to move there, or any other touch input sent to the game is out of scope, however natural it might feel on a DS.
- **Buttons give the game a GBA's buttons.** Which face button gives GBA A, B, L, or R is yours to choose, game by game (Settings > Controls > Button layout). Beyond that, layouts are limited to ones players already know (rule 6).

## 6. Rules are written to be broken.

GBA DS already makes exceptions to the rules above: for example, the four-face-button layouts in the Tony Hawk's Pro Skater games and the SNES layout in Super Mario World. Above all, GBA DS is a fun exercise in making these games more fun to play on a dual-screen handheld. It also has to stay controlled enough that development doesn't get away from its one developer and tester.

What this means in practice:

- **An exception has to earn its place.** It should make the game clearly more fun or easier to play on the device, and be something the player would recognize (the four-button layouts mirror the console versions of those games). Being technically possible is not enough.
- **Every exception is deliberate.** It's written down with the game's other rules and tested like everything else, so it isn't "fixed" later by mistake. Current exceptions include:
  - the four-button and SNES layouts;
  - two-stick controls in first-person shooters (Doom, Doom II, Duke Nukem Advance, both Ecks vs. Sever games and 007: NightFire), off unless you pick them: the left stick moves, the right stick turns, and R1 fires, as in a console shooter. The game still only gets a GBA's buttons, so it turns no faster than it always did;
  - Pokémon Pinball's, Sonic Pinball Party's, and Muppet Pinball Mayhem's tables spread over both screens as one tall view;
  - Mario Power Tennis's court in a match spread over both screens as one tall view that stands still, with the last score the game showed over the court kept in the space under it;
  - Pac-Man Collection's scrolling mazes (Pac-Man's Scroll mode, Pac-Man Arrangement) shown whole over both screens, standing still, with the score bar above and the lives below, as on the arcade's tall screen; Pac-Mania's maze running on above the game onto the top screen, live, with the score moved to its top;
  - DK: King of Swing's levels over both screens as one tall view, the game on the bottom screen and the level above it on the top, with DK climbing across the gap between them;
  - Doom and Doom II: with their status bar on the second screen, the view fills the whole game screen. A second copy of the game draws the extra rows at its top;
  - Duke Nukem Advance: with its HUD on the second screen, the game is made to draw its view in the corners the HUD covered;
  - Sabre Wulf's parchment put together from two of its pages: the armor, camera, and compass beside the coins, keys, and treasure;
  - Klonoa: Empire of Dreams' wooden strip left on the game screen, since the levels are drawn only down to its top edge, with the vision's name from its pause and the lives on it, while the rest of it is on two planks of the same wood on the second screen (not with the full screen patch, which draws the rest of the levels);
  - Super Mario Advance 2's level name moved above its status bar;
  - Sigma Star Saga's figures on foot moved above its map screen, which sits lower for them, without the empty box at its bottom;
  - Shining Soul's and Shining Soul II's Status and Item pages moved down to the middle of the second screen, without the empty text box at their bottom, on the pages' own background carried on;
  - Super Mario Advance's course board, shown before each level, kept under the status bar through the level: trimmed at the top and bottom to fit, with its Ace Coin percentage taken from the pause screen;
  - Alien Hominid's gadget (its pause screen) on the second screen without its choices, with the two bars from the top of the level on it;
  - Cruis'n Velocity's time box after the finish, showing the race's total time (the figure from the results page, added up correctly) in the game's own digits instead of the zeros the game clears it to;
  - Ace Combat Advance's weapon and ammunition during a radio message, when the game takes them off its screen: drawn on the second screen where they always are, from the game's own graphics, so the count is never missing;
  - Madden NFL 2005's play card, twice its size, with its field's own lines carried on to the edges of the second screen, and the game's own blue background put back where the play selection's scoreboard was;
  - Lilo & Stitch's pause panel on the second screen with its boxes emptied of the password, the advice, and the choices, and the level's own counters in them;
  - Jet Grind Radio's second screen while the game is paused: the moment you paused at, in grays and held still, though your skater is in it;
  - River City Ransom EX's Status screen on a plain blue background (one of the game's own pause colors) instead of the tinted street behind it;
  - Game Boy and Game Boy Color games on one screen with the other idle (a real GBA played those cartridges too), with the option of showing the Game Boy's own 160×144 picture as the whole screen instead of centered in the GBA's frame ([[Game Boy games]]);
  - Pokémon Mystery Dungeon: Red Rescue Team's SELECT kept from the game on a dungeon's field, where all it does is hide the field to show the floor map the second screen already shows (with two screens only), and its status line centered on the second screen;
  - in Game Boy games whose cartridge tilts (Kirby Tilt 'n' Tumble), a drag on the touchscreen that tilts it like the left stick, since tilting is the game's only control; in Kirby Tilt 'n' Tumble, in a Touch mode as Yoshi Topsy-Turvy's, where a tap is Kirby's jump, with its buttons and the game's logo leaning with the tilt;
  - Pokémon Pinball (Game Boy Color)'s two-screen field: both halves are live, the ball crosses between them without the pause and white flash a Game Boy has while it loads the other half, each screen keeps its picture through the game's fades round a new ball, the flippers move wherever the ball is, a mode's timer is always on the top screen, and the score bar and the pause menu always on the bottom one;
  - Pokémon Pinball (Game Boy Color)'s logo: the game draws its menu's "Game Start" over the Poké Ball on its title, so the ball's edge under it is filled in from the ball's own colors;
  - WarioWare: Twisted!'s Touch mode, where the touchscreen is a dial that stands in for the cartridge's gyro (the game plays by turning the console) and the second screen shows the game's menu wheel turning with it, with buttons of GBA DS's own;
  - Yoshi Topsy-Turvy's tilting with L and R (the cartridge feels how the console is tilted, and the RG DS Plus can't be tilted while open): its second screen in a level shows Yoshi turning with the tilt, larger, over the game's HUD and dimmed sky, and in a level the HUD's apples taken off the game screen, its bar redrawn there without them and the egg counter from its own pixels, with a line of GBA DS's own text in it, "Press L and R to tilt!" (with the full screen patch, the bar leaves the game screen, and that line is at the top of the second screen);
  - WarioWare, Inc.'s in-betweens: the stage's scene on the second screen, live, with its call-outs on the game screen over the microgame frame (the game's own, held, since the game draws the scene there) and the game's zooms left out; the faces that react after a microgame on both screens while they react; each stage's arrival sliding across the seam from the game screen to the second; the scene going on moving under a microgame, replayed from the in-between's last moments; and in Dr. Crygor's stage the frame kept in its microgame's colors and white line where the game fades it all into the toilet's cyan;
  - Dragon Ball Z: The Legacy of Goku's logo, whose Z is drawn again in the game's own colors where the title screen paints Goku's hair over it, with its black outline made even all round;
  - The Simpsons: Road Rage's logo in its first release, whose road sign is drawn in, in its own colors, where the title screen has Homer, Bart, and Krusty over it. The sign from the game's other release, which nothing covers, shows how;
  - Muppet Pinball Mayhem's logo, where a few pixels of the title's picture inside the letters are made the outline's blue, and the foot of PINBALL's P, with its blue side, is drawn down to the word below it, where the badge covers it;
  - Dragon Ball Z: Buu's Fury's logo, each letter's black outline closed where the title screen leaves a gap;
  - Pinball Tycoon's logo, its ball painted over from its own shading where the title screen puts PRESS START on it and where its shadow fades to black;
  - a game's own window rearranged where there's no other way to show all of what it holds on one GBA screen, as the game would let the player see it by scrolling: its list split into columns, its heading bar or frame made wider from its own end and middle pieces, its own transparency kept over the background it sits on (Final Fantasy Tactics Advance's turn order in two columns, with the Laws below);
  - Final Fantasy V Advance's party screen, the place of START's list of commands filled by the party window going on, from the game's own edges and gradient, instead of left black;
  - Final Fantasy Tactics Advance's Laws on the world map, on the Status screen's checkerboard, so they look as they do in a battle;
  - Mega Man Battle Network's status screen and money counter, from two of the PET's screens, in one frame across the whole screen edged with the counter's own orange border, the money moved below the status;
  - Mega Man Battle Network's maps of the net, which the game doesn't have, drawn from each area's own layout in the game's own tiles, with MegaMan's head marking where he is;
  - Mega Man Battle Network's chips while you choose them: the chip under the cursor and its description (the box R brings up), in one window made of the custom screen's own background across the whole screen, so each chip's description is always up, though the chip's card is then on both screens;
  - Mega Man Battle Network 2's status screen and money, and its maps of the net, as the first game's (the money box's HP line left out, the status below showing it);
  - Mega Man Battle Network 4's maps of the net, as the first two games', with MegaMan's head marking where he is;
  - Mega Man Battle Network 6's maps of the net, as the fourth game's, with MegaMan's head marking where he is; and its START menu's money box split in two, its ZENNY and BUGFRAGS parts side by side under the status screen, each closed with the box's own edges;
  - Grand Theft Auto Advance's Faster CPU setting (off unless you turn it on), its CPU at one and a half times a GBA's, because on a GBA the game can't reach the speed it was written for: it runs smoother and its clock keeps real time;
  - Car Battler Joe's money box kept above the Player status window on the second screen even while the START menu shows it on the game screen;
  - James Bond 007: Everything or Nothing's objectives kept on the second screen under its HUD while the game is paused, even with the game's own Objectives page open on the game screen;
  - Driv3r's city map kept on the second screen while the game's own map is open on the game screen;
  - Kurukuru Kururin's logo at three-quarter size, idle too, so it sits between the HUD's pieces, and its level backdrop fading in from the idle logo as the level opens and back as it ends;
  - Baldur's Gate: Dark Alliance's maps, made from the game's own screens by a copy of the game, and the red X from its quick slots marking where you are;
  - Godzilla: Domination!'s whole arena in a battle, made from the game's own screens by a copy of the game, shrunk to fit between the health bars, with the 1P to 4P tags from its battle results marking where each monster is;
  - Spyro: Season of Ice's maps of its places, made from the game's own screens by a copy of the game, and the head from its lives counter marking where Spyro is;
  - Spyro 2: Season of Flame's maps of its areas, made the same way, and the head from its lives counter marking where Spyro is;
  - Spyro: Attack of the Rhynocs' maps of its places, made the same way, and the icon of the breath Spyro has selected, from its pause screen, marking where he is;
  - Tom and Jerry in Infurnal Escape's maps of its levels, made the same way from the game's playfield, and the head from its lives counter marking where Tom is;
  - Boktai's clock and sunrise and sunset times, three lines of the game's own from its ITEM page, kept on the Map at the top (on both screens when that page is open on the game screen), with the Map's title bar left out; and Boktai 2's and 3's, the same, their sunrise and sunset in a box in the map's corner, edged with the two lines of the map's own name bar;
  - TOCA World Touring Cars' rev dial and course map swapped between the bottom corners of the second screen, the dial's needle taken out of the curbs' layer by its color;
  - Shin Megami Tensei's and Shin Megami Tensei II's automap taller than the game's window, made from the game's own scrolling and drawn over its own grid, which is continued above and below it to fill the second screen.
  - Cartoon Network Speedway's main menu's logo drawn twice its size;
  - an outline round logos whose black lettering can't be seen on a dark screen: MOTHER 1+2's and WarioWare: Twisted!'s (Japan), with a two-pixel rim in the red or yellow the lettering stands on in the game's title, and Top Gear Rally's, with a one-pixel gray line; and the Japanese name under Mario Tennis Advance's logo, with a one-pixel rim in the white of the cloud it stands on, the small black kana and trade mark of Pokémon Mystery Dungeon: Red Rescue Team's in Japan, with one in the white round its lettering, the name under Moto Racer Advance's and CHAMPIONSHIP under SEGA Rally's, with one in the title's white; Pokémon Card GB 2's in Japan and in English, with a one-pixel rim in the white it stands on in the title; and Final Fantasy I & II's, with a white one of two pixels, as the other Final Fantasy games' logos have;
  - the soft edges of some logos (Sonic Advance's, Super Mario Advance's, the Fire Emblem games', and others): the title screen blends the outline into the picture behind it, and those pixels are made see-through by as much as they were background, so the edge is as soft on the second screen as it was on the title;
  - Golden Sun's and Golden Sun: The Lost Age's world map with the game's own pointer on it, since the pointer is how that map says where you are;
  - the subtitle of Golden Sun: The Lost Age's logo, which its title has in thin dark red over blue mountains: the same letters in the gold of the main lettering with a dark edge (in Japan, their own white with a dark edge), so they can be read on any background;
  - Harvest Moon: More Friends of Mineral Town's logo in the USA, where 67 tiny holes in the white letters, which let the title's sky through, are filled in the colors of the letters round them;
  - part of the thin dark red edge of Lady Sia's logo: the title has that color next to the lettering's yellow line, then a pink glow made for its white background, which looked ragged on any other;
  - Breath of Fire's and Breath of Fire II's party overview kept on the second screen through a battle, taken from before it, though the battle's own boxes on the game screen have the live numbers.
  - Custom Robo GX's arena map in a battle, the game's own Holosseum info screen taken before it, with the YOU and ENEMY lettering from the battle's own HP bars moved to where each robo is, though the map has no markers of its own.
  - Tom and Jerry in Infurnal Escape's logo, with one even black outline drawn round Tom, Jerry, and the lettering, where the title's own is broken and fades into the picture behind;
  - DemiKids' logo cut out of its title picture with the DemiKids lettering moved down onto the version's sphere, just above the version's name, and each line of its lettering (in Japan too) given an outline of one thickness all round;
  - logos touched up by hand because the title's background was mixed into their edges: an even outline drawn round Boktai, Car Battler Joe, Custom Robo GX, Densetsu no Stafy, GT Advance 2 and 3, Mario Tennis Advance (Japan), Max Payne (Europe), Mega Man Battle Network 6, Pokémon Pinball: Ruby & Sapphire, WarioWare: Twisted! (USA), Yu-Gi-Oh! The Sacred Cards and Japan's Yu-Gi-Oh! Duel Monsters 8; Mario Golf's golfer drawn as one smooth shape; black behind Tales of Phantasia's lettering; the last M's shadow in Muppet Pinball Mayhem; a few pixels of the subtitle's band in Castlevania: Aria of Sorrow (USA, Europe); and gray in place of the green round Harry Potter's letters;
  - Gunstar Super Heroes' pause screen blue behind its HUD with its bars painted out, the logo made smaller if it doesn't fit there, and a black bar in the HUD's place on the game screen, over what the game leaves there (not with the full screen patch, which draws that part);
  - Tales of Phantasia's little world map, the game's own corner map taken off the game screen and drawn 2½ times as big on the second screen, whether the player has it up or not;
  - Street Fighter Alpha 3's two fighters in a fight: their portraits from the VS screen the game shows before it, kept behind the health bars and the -ism gauges over the stage, where the HUD's own small portraits and names already say who's fighting.
  - Super Street Fighter II Turbo: Revival's two fighters in a fight, for the same reason: their portraits from the VS screen, kept behind the health bars and the super gauges over the stage.
  - widescreen patches: for a game that has one, the game screen shown wider (16:9, 16:10) or taller (4:3) to fit your screen's shape, the margins drawn from the game's own graphics past its screen's edges (the patch makes the game draw them properly). It's off unless you switch the patch on, game by game, and the second screen stays a 240×160 GBA screen;
  - an optional toggle (off by default) that turns a second screen's pages, or swaps its view (the map or the party screen), by hand: a hotkey, and a small partly see-through button in the console's own look, that goes dim when there's nothing to turn and isn't there in games with nothing to turn. It fades the picture to black only while the game is finding the next one, so you can see it working. It touches nothing in the game, and with it off every game shows what it always did.
- **Optional where it can be.** Where an exception changes how the game plays or looks, there's a way back to the original: GBA is the default control layout, and `pinball_live = 0` turns off the pinball games' tall view, Mario Power Tennis's, Pac-Man Collection's, and DK: King of Swing's.
- **Scope is a feature.** Every change has to be built, tested on the real device, and maintained by one person. A smaller, solid feature beats a bigger, fragile one, and that's often the honest answer to a feature request: not "never", but "not at the cost of everything else working".
