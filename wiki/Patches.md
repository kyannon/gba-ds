A patch is a small file that changes a game: a romhack, a translation, or better colors. GBA DS applies it as the game starts, so your game's file stays as it was.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/patches.png" width="480" alt="The Patches page">

## Download a patch

GBA DS has a [patch collection](https://github.com/kyannon/gba-patches) of its own. If there's a patch in it for your copy of a game, you'll see **Patch available!** in the pause menu and in Game options.

1. Open **Patches**. The download is at the top.
2. Choose it. GBA DS saves the patch in the right folder and switches it on.
3. If you're in the game, choose **Restart now**.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/patch-available.png" width="480" alt="The Patches page for Madden NFL 2005, with a patch to download">

New ones can show up without an update to GBA DS. For example:

- **Madden NFL 2005, 2027 Edition:** the teams, players, uniforms, and logos of the 2026 season.
- **Gunstar Super Heroes, full screen:** the picture fills the whole game screen, with no black strip along the top.
- **Klonoa: Empire of Dreams, full screen:** every level fills the whole game screen, with no wooden strip along the bottom.
- **Yoshi Topsy-Turvy, full screen:** every level fills the whole game screen, with no pink bar along the bottom.
- **Taxi 3 in English.** The game only came out in French.

It only offers a patch if your game's file is an exact match, so you won't see one for a game that's already patched.

## Add a patch yourself

1. Start the game once. GBA DS makes a folder for it inside `patches`, like `patches/Metroid - Zero Mission (USA, Australia)`.
2. Copy the patch into that folder. `.ips`, `.ups`, `.bps`, and `.xdelta` files all work.
3. Pause and choose **Patches**. Or, in the game list, press **Y** on the game and choose **Patches**.
4. Switch it on. If you're in the game, choose **Restart now**.

GBA DS knows a lot of patches. It tells you when one has been tested, and when one was made for a different version of your game.

## Using more than one

You can have up to seven on at once. They're applied from top to bottom. To move one, select it and press **Left** or **Right**.

- **Fails** means it can't go there. Move it to the top. Only `.ips` patches can go below another one.
- **Some patches move by themselves.** If GBA DS knows that one patch needs another one first, it puts them in that order and tells you why.
- **A name in gold** means it changes some of the same things as the one above. They may not get along.

## Your saves

A patched game gets saves of its own, so a romhack can't mix up your progress in the original. If a patch only changes colors, say, and you'd like to keep your saves, turn off **Separate battery save** and **Separate save states** at the top of the list.

## Widescreen patches

A few games have patches for wider screens. If there's one that fits the shape of one of your screens, **Patch available!** shows for it, like any other download.

## Limits

- **Achievements are off** while a patch is on. RetroAchievements doesn't allow them.
- **An `.ips` file doesn't say which game it's for.** If GBA DS doesn't know it, it will apply it anyway, even to the wrong version.
- **Compressed `.xdelta` files** can't be read. Patch the game on a computer first.
- **Two patches that change the same things** might clash, even without a warning you can trust. Try them and see.
- **On Android,** games started from another app may not get their patches.
- **On the New 3DS and in the web player,** there are no patches to download, but you can add your own. Widescreen and full screen patches don't work on the New 3DS.

See [[Romhacks and patched games]] for what's been tested.
