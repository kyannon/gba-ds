How the picture looks. Open **Settings** and choose **Display**.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/settings-display.png" width="480" alt="The Display tab">

The usual choice is in **bold**.

| Setting | What it does | Choices |
|---|---|---|
| **Game screen scale** | How the game fills its screen. [See below](#game-screen-scale). | **Pixel perfect**, Fit to screen, Zoom, Stretch, Edge stretch |
| **Scaling filter** | How the pixels are made bigger. [See below](#scaling-filter). | **Sharp**, Smooth, and seven others |
| **Shader** | A pattern over the picture, like an old screen's. [See below](#shaders). | **Off**, and six patterns |
| **Color correction** | Shows colors as a real GBA screen did. | On, **Off** |

## More options

| Setting | What it does | Choices |
|---|---|---|
| **Second screen scale** | How the second screen's picture fills its screen. | **Same as game screen**, or any of the sizes above |
| **LCD ghosting** | Moving things leave a short trail, like on a GBA. It also makes flickering things look see-through, as they were meant to. | On, **Off** |
| **Shader pattern strength** | How dark the LCD grid, Scanlines, and Soft cells are. | 0 to 100%, **25%** |
| **Match screen brightness** | Keeps both screens at the same brightness. | **On**, Off |
| **Top screen brightness** | Darkens the top screen. | 20% to **100%** |
| **Bottom screen brightness** | Darkens the bottom screen. Turn off Match screen brightness first. | 20% to **100%** |

Brightness only changes GBA DS's picture. It can't go brighter than your device is set to.

## Game screen scale

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/screen-scales.png" width="720" alt="The five sizes on a 4:3 screen">

| Size | What it does |
|---|---|
| **Pixel perfect** | Every GBA pixel is exactly the same size, so it's as sharp as it gets. There's a small border. |
| **Fit to screen** | As big as it can be without cutting anything off or changing its shape. |
| **Zoom** | Fills the screen from top to bottom and cuts off the sides. |
| **Stretch** | Fills the whole screen. Everything gets a little taller or wider. |
| **Edge stretch** | Fills the whole screen too, but stretches the edges more than the middle, where you're looking. |

## Shaders

A shader draws a fine pattern over every pixel, so the picture looks more like it did on an old handheld. It covers both screens.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/shaders.png" width="720" alt="The seven shaders up close">

| Shader | What it looks like |
|---|---|
| **Off** | Plain, clean pixels. |
| **LCD grid** | Thin lines between the pixels, like a GBA screen. |
| **Scanlines** | A dark line under each row, like an old TV. |
| **Soft cells** | Each pixel gets a little darker toward its edges. It's gentler than the grid. |
| **Subpixels (Light)** | The tiny red, green, and blue stripes of a GBA screen. This is the one for dim screens. |
| **Subpixels** | The same stripes, a bit stronger. |
| **Subpixels (Strong)** | The strongest stripes, for very bright screens. |

**Limits**

- Shaders switch off while a smoothing filter (Scale2x and up) is on.
- On the **RG DS**, there isn't room for the colored stripes, so the Subpixels shaders come out gray, and Soft cells looks like the grid.
- The **New 3DS** has no shaders.
- **HOME + D-pad down** turns your shader off and on again while you play.

## Scaling filter

A filter decides how small pixels become big ones. The smoothing filters redraw the jagged edges as curves.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/scaling-filters.png" width="720" alt="The nine filters up close">

| Filter | What it looks like | How heavy |
|---|---|---|
| **Sharp** | Clean, square pixels. | Light |
| **Smooth** | Soft and blurry. | Light |
| **Scale2x** | Rounds off the corners a little. | Medium |
| **Scale4x** | Scale2x done twice, so the edges are smoother. | Medium |
| **hq2x** | Smooth edges with soft blending. | Medium |
| **MMPX** | Smooths edges but keeps small details like eyes and text. | Heavy |
| **xBR-lv2** | Smooth, clean curves. | Heavy |
| **xBR-lv3** | Even rounder curves. | Heavy |
| **OmniScale** | Smooth edges, close to xBR but crisper. | Heavy |

**Limits**

- The four heavy ones are grayed out on the **RG DS Plus**, as its graphics chip can't keep up. The picture stays Sharp there. Your choice is kept in case you move to a stronger device.
- On a chip nobody has tried yet, they work, with a note that they may be slow.
- The **New 3DS** only has Sharp and Smooth.

## Color correction

GBA games were often drawn in very bright colors, to make up for the GBA's dark screen. On a modern screen that can look garish. Color correction tones them down to what you'd have seen back then.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/color-correction.png" width="720" alt="The same picture with color correction off and on">

## Game Boy games

These are under **More options** in the game list's Settings, and in the pause menu while you play a Game Boy game. See [[Game Boy games]] for more on them.

| Setting | What it does | Choices |
|---|---|---|
| **GB size** | Shows the game small inside a GBA-sized picture, or lets it fill the screen. | **GBA frame**, Game Boy screen |
| **GB scale** | How it fills the screen, when GB size is Game Boy screen. | **Pixel perfect**, Fit, Stretch |
| **GB palette** | The colors of black-and-white games. | **The game's own**, DMG (the first Game Boy's green), Pocket, Light, Grayscale, Super Game Boy |
| **Dual-mode games** | For games that worked on both the Game Boy and the Game Boy Color. | **In color**, In black and white |
| **GB border** | The frame that some games had on a Super Game Boy. | **None**, Super Game Boy |
| **GB color correction** | Shows colors as an old screen did. | **As GBA** (the same as your GBA games), Off, Game Boy Color, Game Boy Advance |
| **GB ghosting** | The blur of an old screen. | **As GBA**, Off, Light, Smart (only smooths flicker), Strong |
| **GB shader** | A pattern over the picture. | **As GBA**, Off, LCD grid, Scanlines, Soft cells, Dot matrix (a grid with a faint shadow) |

**Limits**

- GB palette, Dual-mode games, and GB border change when the game starts again.
- A setting that doesn't fit the game is grayed out, with the reason under it.
- The New 3DS doesn't play Game Boy games.
