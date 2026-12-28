# Taxi 3: English translation

This patch puts Taxi 3 (Game Boy Advance, 2003) in English. The game came out only in French. It was developed by Visual Impact and published by Ubisoft.

- **Patch:** `Taxi 3 (English) v1.0.ips`
- **Date:** December 27, 2026
- **For:** the French game, `Taxi 3 (France).gba`

The patch does not include the game. You need your own copy.

## How to use it

### Check your ROM

The patch works only on the original French ROM. Don't use it on a ROM that is already patched, for example with the Spanish translation.

| Check | Original French ROM |
|---|---|
| Size | 8 MB (8,388,608 bytes) |
| CRC32 | `2D2B0C11` |
| MD5 | `577E264B8B907C407E8D03DAC71500C6` |
| SHA-1 | `1140FEADEE8E5CD85F83FD6E98EF6685C1093945` |

After patching, the CRC32 is `39F2E6FD`.

### In GBA DS

GBA DS applies the patch each time the game starts. Your ROM file stays as it is.

1. Start Taxi 3 once, then close it. GBA DS makes a folder for its patches: `gba-ds/patches/TAXI 3 (AXQF)`.
2. Copy `Taxi 3 (English) v1.0.ips` into that folder.
3. Start the game again. Open the pause menu, choose **Patches**, and switch the patch on.
4. Choose **Restart now** when GBA DS asks.

You can also put the patch in the same folder as your ROM and give it the same name as the ROM. For example, `Taxi 3 (France).ips` goes with `Taxi 3 (France).gba`. It is then always on.

Taxi 3 is not on GBA DS's list of supported games. If you don't see it in the game list, go to **Settings** > **System** > **Games shown** and choose to show every game. It plays on one screen.

### In other emulators, or on a flash cartridge

Apply the patch to a copy of your ROM with a program that reads `.ips` files, such as Lunar IPS or Flips. Then play the patched copy.

## What is in English

- All the game's own text: menus, mission briefings, objectives, messages during a mission, results and staff credits.
- The film credits picture at start-up.
- The label on the map for missions 8 and 12, which now says "Ski resort".

Names of people and places are unchanged.

## How it was made

kyannon directed the translation, then reviewed and edited the text. Claude, an AI model made by Anthropic, wrote the first English version, changed the ROM and ran the tests.

1. **Find the text.** An earlier Spanish translation by Max1323 (version 1.0, April 7, 2020) showed where the text is in the ROM.
2. **Translate.** Each line was translated from the French, then compared with the Spanish. Where the two disagree, the English follows the French. For example, "filature" means following someone in secret, but the Spanish reads it as a spinning mill.
3. **Review.** kyannon read every line in a table of the French, Spanish and English, with where each line appears, and rewrote many of them.
4. **Fit the text to the screen.** Each line was measured with the game's own letters. No paragraph ends with a single word on a line by itself.
5. **Redraw the pictures.** Only the translated words were drawn again. The names in the film credits are the original pixels.
6. **Test.** The menus, briefings, maps, objectives and results were checked in an emulator (mGBA, the one inside GBA DS). All 12 missions were started and driven for about 15 seconds.

Some choices that differ from the French:

- The French calls one passenger both "général" and "colonel". The English always says "general".
- The hardest level is "Expert" in the options menu, to match the end of the game. The French menu says "difficile" ("difficult").

## What has not been tested

No mission has been played to the end with this patch. These messages were measured to fit, but not seen on screen:

- "Well done!" at a checkpoint
- "Mission complete!" and "Competition mode unlocked!"
- your place at the end of a race, such as "You finished second", and "Bravo! You won!"
- "Too late" in missions 10 and 11
- the messages after you enter a password
- "Not very fast, was it?" and "These speed cameras are junk!" in the results

If something looks wrong, please [open an issue](https://github.com/kyannon/gba-ds/issues) with a screenshot.

## For translators: how the game stores its text

Addresses are positions in the ROM file.

- **List of resources:** `0x32AC0`, 16 bytes each: type, size, offset and 0. The data starts at `0x32AC0` + offset - 4.
- **Main text:** resource 73, at `0x43C260`. It starts with a table of 32-bit offsets, 9 for each entry, and the game uses the first of the 9. Each entry has a type byte, X, Y, the text and a zero byte. Because of the table, a line can be longer or shorter than the French.
- **Short messages:** `0x2E840` to `0x2E88B` and `0x30300` to `0x30E67`. The code points to each one. This patch moves four that are longer than the French to free space at `0x7FA000`.
- **Line breaks:** `%`, `$`, `#` and `*`, depending on the screen.
- **Letters:** the font has no accented capitals, no `&` and no `/`.
- **Room on screen:** 8 lines of about 37 letters in briefings and results, and 4 lines of about 11 letters in the pause menu's objectives.
- **Pictures:** resources of type `0x12345678`. After 4 bytes (`67 45 23 01`), the data is packed with LZSS: a 4,096-byte window that starts at `0xFEE`, where a 1 bit means a plain byte, lowest bit first. Unpacked, a full-screen picture is 512 bytes of palette, then 240 x 160 pixels of one byte each. The film credits are resource 86, and the map for missions 8 and 12 is resource 92.

## Credits

- **Direction, review and editing:** kyannon
- **English text, ROM changes and pictures:** Claude
- **Spanish translation used as a guide:** Max1323

This is an unofficial fan translation. Taxi 3 belongs to its owners, who did not make or approve this patch.
