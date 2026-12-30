A save state is a snapshot of your game. You can make one anywhere and come right back to it.

The game's own saves work as always, too. They're separate, so nothing here can touch them.

## Slots

You get ten for each game. Pause and choose **Save state** or **Load state**.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/save-states.png" width="480" alt="The save state slots">

- **A** saves to the slot, or loads it.
- **X** deletes the one you've selected. Press it twice.
- **L1** and **R1** change the slot.

## The quick state

There's one extra slot for when you're in a hurry. **HOME + R1** saves it, and **HOME + L1** loads it. It's also on the quick bar.

## Picking up where you left off

When you close a game, GBA DS saves your place. When you start it again, you're right back there. If you've saved to a slot since, it uses that one instead. The game list tells you which it will be.

To start from an older state, press **Y** on the game and choose **Load from save state**.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/load-from-save-state.png" width="480" alt="Choosing a save state from the game list">

You can turn either half off: **Save on quit** and **Auto-load** are in [[Play settings]].

### If you started over

Say you're halfway through a game, and you start it from the beginning just to have a look. When you close it, GBA DS saves your new place, but it keeps the old one too. It's called **Previous auto save**, and it's under **Load from save state**.

GBA DS keeps one of these for each game. A quick look doesn't count: a place less than a minute into the game never replaces the one it kept.

## Sharing with RetroArch

You can save in RetroArch and carry on in GBA DS, or the other way round.

1. Go to **Settings > System > More options > Saves and folders**.
2. Set **Save states** to **Shared with RetroArch**.
3. If GBA DS doesn't find RetroArch's folder, choose it under **RetroArch's State Folder**.

Now your ten slots are RetroArch's slots 0 to 9, and there's one copy of each.

**Limits**

- RetroArch has to use its **mGBA** core. States from other cores won't load.
- The quick state isn't shared. Neither are the states of a game with patches on.
- RetroArch from **Steam** may have an older mGBA that can't load GBA DS's states. The version from [retroarch.com](https://www.retroarch.com/) can.
- **On Android,** some versions of RetroArch keep their states where other apps can't see them. In RetroArch, go to **Settings > Directory > Save States** and choose a folder on your storage. Then choose the same one in GBA DS.

## When a state won't load well

- **From a different version of the game:** a state made with a patch on may not work without it. GBA DS warns you.
- **"Saved with a GBA BIOS":** see **GBA BIOS** in [[System settings]].
- **From a New 3DS:** its states only work on a New 3DS, and it can't load states from anywhere else.
