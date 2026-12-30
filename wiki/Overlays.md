An overlay is a frame around the picture. It never covers the game.

GBA DS comes with one of its own, called the bezel, and you can use your own art instead. Go to **Settings > Layout > Bezel**:

- **Generated** is GBA DS's bezel.
- **Custom** uses your pictures.
- **Off** leaves the space black.

## Change the bezel's colors

Go to **Settings > Layout > More options > Bezel colors** and choose the inner or outer color. You'll see it on the bezel as you pick.

- **By touch,** drag in the square and along the strip, or tap one of the colors.
- **With buttons,** use the D-pad for the shade and **L1** and **R1** for the hue. **X** steps through the ready-made colors, and **Y** lets you type a hex code.
- **A** keeps it, and **B** leaves it as it was.

**Bezel logo** hides or shows the GBA DS logo, and **Bezel on** picks which screens have a bezel. All of these can be [set for one game](Settings#settings-for-one-game).

## Use your own art

1. Make a PNG the size of your screen: 1024×768 on the RG DS Plus, or 640×480 on the RG DS.
2. Leave it see-through where the game goes. The sizes are below.
3. Name it `top.png` or `bottom.png`, and put it in GBA DS's `overlays` folder.
4. Set **Bezel** to **Custom**.

If a screen has no picture of its own, it gets GBA DS's bezel.

### Where the game goes

| Game screen scale | RG DS Plus | RG DS |
|---|---|---|
| Pixel perfect | 960×640, at x 32, y 64 | 480×320, at x 80, y 80 |
| Fit to screen | 1024×682, at x 0, y 43 | 640×426, at x 0, y 27 |
| Zoom, Stretch, Edge stretch | The whole screen | The whole screen |

## Under the hood: names for special cases

You can have different art for one game, one size, or one arrangement by adding to the name. The parts go in this order, with dashes between them. Only the screen is required:

`<game code>-<screen>-<scale>-<shapes>-no_gap.png`

| Part | What to put |
|---|---|
| Game code | The game's four letters, like `A2CE`. They're in the tables for each [compatible game](Compatible-games). |
| Screen | `top` or `bottom` |
| Scale | `integer` (Pixel perfect), `fit`, `zoom`, `stretch`, or `edges` |
| Shapes | `aspect` or `size`, if **Screen shapes** is set to match them |
| `no_gap` | Add this if **Screen placement** is **Close to the hinge** |

GBA DS uses the most specific picture it finds. So `A2CE-top-fit.png` beats `A2CE-top.png`, which beats `top.png`.

**With Close to the hinge,** pictures without `-no_gap` are ignored, as they'd cover part of the game. Here's where the game goes then:

| | Top screen | Bottom screen |
|---|---|---|
| RG DS Plus, Pixel perfect | 960×640, at x 32, y 128 | 960×640, at x 32, y 0 |
| RG DS Plus, Fit to screen | 1024×682, at x 0, y 86 | 1024×682, at x 0, y 0 |
| RG DS, Pixel perfect | 480×320, at x 80, y 160 | 480×320, at x 80, y 0 |
| RG DS, Fit to screen | 640×426, at x 0, y 54 | 640×426, at x 0, y 0 |

**With Screen shapes set to match,** on devices like the AYN Thor, the wider screen's picture goes into a smaller area. On the Thor's top screen (1920×1080):

- **Match aspect ratios** gives 1240×1080, at x 340, y 0.
- **Match sizes and shapes** gives about 1086×946, at x 417, y 134. It depends on your device, so check the line that starts with `screen shapes:` in `gba-ds.log`.

Older names with `primary` (the game's screen) and `secondary` (the other one) still work. Those follow their picture when you swap screens.
