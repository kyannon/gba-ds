A patch is a small file that changes a game: a romhack, a translation, or better colors. GBA DS applies it as the game starts, so your game's file stays as it was.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/patches.png" width="480" alt="The Patches page">

## Add a patch

1. Start the game once. GBA DS makes a folder for it inside `patches`, like `patches/Metroid - Zero Mission (USA, Australia)`.
2. Copy the patch into that folder. `.ips`, `.ups`, `.bps`, and `.xdelta` files all work.
3. Pause and choose **Patches**. Or, in the game list, press **Y** on the game and choose **Patches**.
4. Switch it on. If you're in the game, choose **Restart now**.

GBA DS knows a lot of patches. It tells you when one has been tested, and when one was made for a different version of your game.

## Using more than one

You can have up to seven on at once. They're applied from top to bottom. To move one, select it and press **Left** or **Right**.

- **Fails** means it can't go there. Move it to the top. Only `.ips` patches can go below another one.
- **A name in gold** means it changes some of the same things as the one above. They may not get along.

## Your saves

A patched game gets saves of its own, so a romhack can't mix up your progress in the original. If a patch only changes colors, say, and you'd like to keep your saves, turn off **Separate battery save** and **Separate save states** at the top of the list.

## Widescreen patches

A few games have patches for wider screens. If there's one for the shape of yours, it's offered on the Patches page to download. You won't see any on the RG DS Plus, as its screens aren't wide.

## Limits

- **Achievements are off** while a patch is on. RetroAchievements doesn't allow them.
- **An `.ips` file doesn't say which game it's for.** If GBA DS doesn't know it, it will apply it anyway, even to the wrong version.
- **Compressed `.xdelta` files** can't be read. Patch the game on a computer first.
- **Two patches that change the same things** might clash, even without a warning you can trust. Try them and see.
- **On Android,** games started from another app may not get their patches.
- **Widescreen patches** don't work on the New 3DS.

See [[Romhacks and patched games]] for what's been tested.
