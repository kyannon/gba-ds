GBA DS also plays Game Boy and Game Boy Color games, the way a Game Boy Advance itself did: **on one screen, with the other screen idle**. A Game Boy game GBA DS knows (Kirby Tilt 'n' Tumble, see [Supported games](Supported-games)) shows its logo on the other screen, as GBA games do; Pokémon Pinball is played over both screens; the rest leave the second one plain dark grey. This page is what is different about them.

## Getting the games in

Game Boy and Game Boy Color games aren't listed until you turn them on. You can do that in first-time setup, or later in **Settings** > **System** > **ROM folders**:

1. Turn on **Game Boy games**, **Game Boy Color games**, or both.
2. If GBA DS asks where the games are, choose the folder. On Linux it looks for a `gb` and a `gbc` folder beside your GBA folder first (`/storage/roms/gb`, `/storage/roms/gbc`). On Android you always choose the folders yourself.
3. To see games without second-screen support, set **Games shown** to **All games**. They're marked "One screen only".

Games can be `.gb` or `.gbc` files, or a `.zip` or `.7z` with one inside. Game Boy games in your GBA folder are listed too once their system is on.

Start the games from GBA DS's list. Starting them from EmulationStation, BananaOS's list or an Android frontend isn't set up yet: use GBA DS's own list. Saves, save states, rewind, cheats and the pause menu work as for a GBA game.

## How they look

By default the game's picture (160×144) is shown at the GBA's own pixel size, in the middle of the 240×160 screen with black around it, in the colours a Game Boy Color gave it (a game made for the plain Game Boy gets the palette the Color's boot screen gave it, grey if it had none). The second screen is plain dark grey, or the game's logo for a game GBA DS knows.

The pause menu's **Display** page (and Settings > Display) has a group of **Game Boy** rows for these games only:

- **Game Boy size**: **GBA frame** (the default, as above) or **Game Boy screen**, where the 160×144 picture is the whole screen. This is an exception to the [[Philosophy]]'s first principle, there because it's how people play these games. Where a game is played over both screens (Pokémon Pinball), it is both screens' size.
- **Game Boy scale** (with the Game Boy screen): **Pixel Perfect** (whole-number scale: 5× on the RG DS Plus, 3× on the RG DS), **Fit** (as large as it goes in its own 10:9 shape) or **Stretch** (the whole screen). It sizes the second screen too, unless you pick another **Second screen scale**: for a game over both screens, **Fit** fills both from top to bottom.
- **Game Boy palette**: for games that play in monochrome: **Game's own** (the default: the colours the game was made with, which for a game that supports the Super Game Boy, such as Castlevania Legends, are the ones it gave the Super Game Boy, without the border), **DMG** (the first Game Boy's greens), **Pocket**, **Light**, **Grayscale** or **Super Game Boy** (the same as Game's own for those games). Not for games made for the Game Boy Color alone, whose colours are their own.
- **Dual-mode games**: games made for both a Game Boy and a Game Boy Color (Pokémon Gold and Silver, for example) play **In colour** by default; **In black and white** plays them as on a plain Game Boy, with the palette above. Only for those games.
- **Game Boy border**: **None** (the default) or **Super Game Boy**, for games that support the Super Game Boy (Castlevania Legends, Donkey Kong (1994) and the other "SGB Enhanced" games): the game's own border around its picture, as a Super Game Boy showed it. The picture is then 256×224 and fills the screen at the Game Boy scale above, whatever the Game Boy size says; the game draws its border a moment after it starts, so the border is black until then (a game that never sends one keeps a black border). The colours are the Super Game Boy's, so the palette row is greyed out while the border is on.
- **Game Boy color correction**: **As GBA** (follows Display > Color correction), **Off**, **Game Boy Color** (a Color's washed, mixed colours) or **Game Boy Advance** (a GBA's screen).
- **Game Boy ghosting**: **As GBA** (follows LCD ghosting), **Off**, **Light** (each frame half and half with the one before), **Smart** (only things that flicker are blended, so scrolling stays sharp) or **Strong** (slow trails, like the first Game Boy's screen).
- **Game Boy shader**: **As GBA** (follows Shader and its strength), **Off**, **LCD Grid**, **Scanlines**, **Soft Cells** or **Dot matrix** (the grid plus the faint shadow a Game Boy's screen put behind dark things).

A row that can't apply to the game you're playing is greyed out and says why.

**Palette, dual-mode and border changes count from the next start**, so when you close the menu after changing one, GBA DS asks: **Restart now** starts the game over from the top, or **Discard changes** puts the setting back. A resume point made with other colours isn't resumed (the game starts over and says so).

## Tilt cartridges

A few Game Boy cartridges read how the console is tilted (Kirby Tilt 'n' Tumble). In those games:

- **The left stick tilts the cartridge**: push it the way the ball should roll. In these games it doesn't press the D-pad (it still does in the menus).
- **R flicks the console upwards**: in Kirby Tilt 'n' Tumble, that's a jump.
- **Touch** on the second screen (or HOME + A) switches to tipping it by touch: drag on the touchscreen and the game tips towards your finger, the further from where it went down, the more; lift to level it again; a quick tap is the flick (Kirby jumps). **Tilt** switches back and **Menu** opens the pause menu.

When the game asks you to hold the Game Boy flat and press A, just press A.

## Known issues

- The shades of DMG, Pocket and Light, the Game Boy Color's colour matrix and the dot matrix's look are first guesses and may change.
- A Super Game Boy game runs about 2 % slower than on a real Super Game Boy (GBA DS keeps every Game Boy game at the GBA's speed), and the Super Game Boy's own sound effects and controller features aren't played. Cartridges that rumble (Pokémon Pinball) do it in short, gentle pulses, at most four a second, since the RG DS Plus can freeze when its motor is worked harder; **Rumble strength** at 0% turns it off. No Game Boy Camera or link cable. A tilt cartridge reads the stick, R and the touchscreen, not the device's own motion sensor. No RetroAchievements for these games, and RetroArch's shared save states aren't checked.
- mGBA's Game Boy core is mGBA's: a timing-sensitive game may show problems that belong to it.
