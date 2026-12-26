# GBA DS's menus on the New 3DS

The reworked menus (issue #112) were drawn for screens of 480 lines and more. On the New 3DS's
400 x 240 top screen and 320 x 240 bottom screen, the same layouts came out with row names about
7 pixels tall, help text 5 pixels tall and the pause menu's status lines 3 pixels tall. They also
offered settings the 3DS build can't use. This page explains the changes made for the 3DS
(rule HW-18 in `docs/HARDWARE.md`), the questions still open, and what to check on a console.

None of this has been run on a 3DS yet. It was built and checked on the desktop at the 3DS's
screen sizes, with the same text scale the 3DS uses.

## What changed, and why

All of it is behind one switch, `ui_ctr_menus()`. It's always on in the 3DS build and off
everywhere else, so other devices are unchanged.

**Text you can read.** Settings use a larger layout unit on the 3DS, about 1.35 times the old
one. That gives five rows a page, with row names about 9 pixels tall and values about 8.
The two things that couldn't grow were moved to the top screen, which only showed the game's
logo while a menu was open:
- the chosen row's help;
- the line saying whom the settings are for (all games, or this game).

In a game, that text sits in a band over the lower part of the top screen, so a setting's
effect on the picture can still be seen. The pause menu, the game list's second line and the
help bars got larger text in the same way.

**Nothing that does nothing.** The 3DS build has no rewind, no rumble motor, no Game Boy games,
no shaders (no upscalers, and since Dec 25 no LCD grid, scanlines or subpixels either: its screens
are too coarse for the patterns to show, so they cost speed for nothing) and no RetroAchievements (`3ds/README.md`, "What isn't there"). It always
has exactly two screens, in a fixed position, with fixed buttons. So the 3DS menus leave out:

| Where | Left out |
|---|---|
| Settings > Play | Rewind, Rewind length, Rumble strength, Game Boy Player |
| Settings > Display | the Game Boy games rows, Shader, Shader pattern strength; Scaling filter only steps Sharp / Smooth |
| Settings > Layout | Screens used, Use both screens as one, Screen placement, Screen shapes |
| Settings > Controls | Map buttons, SELECT + START opens the menu; in Hotkeys, the shader and rewind ones |
| Pause menu | Rewind, Shader, Achievements, Screenshot (three tiles a row instead of five) |
| Game list | the three-across grid (names wrapped to 5 pixels); the list and two-across stay |
| First-time setup | How do you play (always the console's buttons), Your screens' placement question, the LCD grid in Like a GBA screen and the shader hotkey's hint |

**The 3DS's own button names.**
- HOME becomes ZL (GBA DS's menu button there).
- R2 becomes ZR.
- "Left stick" becomes Circle Pad.
- A few long values are shortened, for example "Tap the screen or HOME" becomes "Tap or ZL" and
  "Supported games only" becomes "Supported".

This happens in one place (`i18n_ctr_words`), so it covers every translated text and hotkey name.

**Sharp on its screens.** The first 3DS build looked blurry even where the text was big enough. Every
letter was Jost drawn with soft grey edges, placed at fractions of a pixel. Every rounded corner was a large
disc picture shrunk to 2 to 4 pixels. At the 3DS's pixel sizes both come out as smears. The 3DS build now
draws its menus for its own pixels:
- **Text:** a bitmap font made from upright Jost (`tools/make_ctrfont.py` writes `src/ctrfont.c`). Other
  devices use Jost's italics, but slanted letters don't read at the 3DS's pixel sizes, so the 3DS's are
  upright. It's one weight throughout, Jost Medium, for labels, headings and body text alike (the
  owner, Dec 24 and 25: the bolder weights read as choppy at these sizes). Each size, 8 to 20 pixels tall, is drawn smooth by
  FreeType and then cut at one darkness for every size (the 8 and 9 pixel sizes' recipe, which the owner
  liked; Dec 25), so every pixel is fully on or off and the strokes stay one
  pixel wide at the small sizes. Up to 9 pixels tall, letters are spaced evenly, a pixel apart; above
  that, by the font's own widths rounded to whole pixels, as one pixel crowded the larger letters. Below 8 pixels tall it uses
  GBA DS's own pixel font (the quick bar's), one weight. Chinese, Japanese and Korean text keeps the
  smooth fonts: a 1-bit kanji at that size can't be read.
- **Big text and the pause menu** (the owner, Dec 25): text 12 pixels tall and up is GBA DS's own pixel
  font at exactly twice its size (6 or 7 pixels, doubled), every stroke two pixels wide, where Jost cut
  to whole pixels at those sizes had uneven stems. The pause menu uses only the pixel font's sizes: 7
  for every label (as Save state's), 6 for the values under them, and doubled for Resume; its icons are
  spaced by the size they're drawn at.
- **One font family** (the owner, Dec 25): every 3DS menu text is GBA DS's pixel font at the pause menu's
  sizes, 6 and 7 pixels and those doubled; the Jost bitmaps are left for text the pixel font can't draw
  (accented letters, Chinese, Japanese, Korean). The help on Settings' top screen is at 7.
- **The GBA DS logo** in the bottom bars is shrunk to its exact size by averaging its pixels
  (`ui_brand_exact`), up to 14 pixels tall, where the GPU's squeeze lost whole rows and columns.
- **Bigger where there's room** (the owner, Dec 24): the settings rows' names are 10 pixels tall, the
  game list's names 9, the settings help on the top screen as large as fits, the header buttons' words 8.
  First-time setup lays out at 2 pixels a unit on the bottom screen (1.6 on the top), so its buttons
  and words are about twice their first size, with the quick bar picture at its own size on step 6.
- **Icons drawn for the 3DS:** the settings tabs (12 x 12) and the game list's header (gear, moon or
  sun, view; 9 x 9) are pixel pictures drawn for its screens, where the others' shapes, shrunk, were
  clipped or overlapped their words. The pause menu's icons were pixel art already; they're now spaced
  by the size they're drawn at. Button prompts (A, B, and L / R for the shoulder buttons, as the 3DS
  names them) are drawn as pixel shapes with their letter, not shrunk artwork.
- **Buttons and rows:** the same layers as everywhere else (the coloured ring round the chosen one, the
  dark edge under it, the border and the lighter rim, a darker body with a lighter upper part and a
  highlight along its top), drawn as whole-pixel lines. The corners are stepped pixels instead of a
  shrunk disc, and the six gradient bands are two flat tones.
- Discs, pills and switches use the same stepped corners.

**What stayed as it was.**
- The quick bar already reads well: it's drawn in the game's own pixels.
- Game options and the save state grid are unchanged.
- Pictures stay scaled smoothly: the GBA DS logo in the bottom bars and on setup's top screen, and game
  logos. They are artwork, not drawn shapes.

## Outstanding questions

1. **Sharing save states with RetroArch** (Settings > System > Saves and folders): does RetroArch's
   3DS folder work with it? If not, the row should be hidden there too.
2. **The LCD pattern**: settled (Dec 25): no shaders on the 3DS, and their rows are gone.
3. **Brightness rows**: the console has its own brightness. Keep GBA DS's top and bottom
   brightness, or hide them?
4. **Bug report**: it works without its 10-second history on the 3DS. Is its on-screen keyboard
   usable at 320 x 240?
5. **First-time setup**: its text is still small (4 to 5 pixels). Options are to accept that, cut
   setup on the 3DS to the language only, or skip it and keep the defaults.
6. **L1 / R1 pictures**: the settings tabs and the pause help bar show the L1 / R1 button
   pictures, where the 3DS has L and R. They are pictures, so they need new artwork or a
   3DS-only drawn label.
7. **Old 3DS**: it has no ZL. The 3DS build is for the New 3DS, so nothing was done for it.

## Testing on a New 3DS (or New 2DS XL)

Install the `.cia` (HOME Menu) or `.3dsx` (Homebrew Launcher) from the 3DS workflow's run.
Note the console model and the build's version on the bottom screen.

1. **First start**: setup should say "step 1 of 7" and go Language, then Your screens with only
   the Frame choice, then the look, pages, pause, quick bar and per-game steps. Step 5 should
   offer "Tap or ZL" and "ZL only".
2. **Game list**: names and the "Not played yet" line under them should be readable at arm's
   length. X should switch between the list and two logos across, never three. The help bar at
   the bottom should read "Change view", "Settings", "Quit".
3. **Settings from the game list (SELECT)**: in each tab, the top screen shows the tab, "All
   games", the chosen row's name in large letters and its help. Move up and down: it should
   follow. Check that none of the left-out rows in the table above appear, also under More
   options. In Display, Scaling filter should go Sharp, Smooth, Sharp.
4. **Settings in a game** (ZL, then All settings): the top screen keeps the game, with a band
   across its lower part showing the row's name and help. Change Game screen scale: the picture
   above the band should change at once. The bottom help bar says "For all games".
5. **Pause menu** (ZL): three tiles in each of the two middle rows (Fast forward, Swap screens,
   Screen scale; Cheats, Patches, Bug report). Each should do what it says. Swap screens should
   put the game on the bottom screen and back.
6. **Button names**: Settings > Controls should say "Circle Pad as D-pad" and "What opens the
   menu: Tap or ZL". Hotkeys should name ZL, and Settings > Play's Fast forward help should say
   "Hold ZR to play faster".
7. **Sharpness**: hold the console close to any menu. Letters should have no grey edges, and the
   corners of buttons should be small pixel steps, not soft blurs. The game list's logos, the GBA DS
   logo in the bottom bar and the L1 / R1 pictures are expected to stay soft.
8. **Readability**: send a photo of the bottom screen in Settings, the pause menu and the game
   list, held at a normal distance. Anything still hard to read goes on the list for the next
   round.
9. **The open questions above**: if you can, try Saves and folders' RetroArch sharing and the bug report, and say what happened.

On the desktop, the same menus come up with
`GBADS_CTR_MENUS=1 GBADS_WINDOW=400x480 GBADS_SCREENS=400x240,320x240 build/host/gba-ds ...`
(the 3DS's text scale and words). The host build still offers what the 3DS build doesn't have,
such as Updates.
