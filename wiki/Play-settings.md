Speed, saving, and feel. Open **Settings** and choose **Play**.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/settings-play.png" width="480" alt="The Play tab">

The usual choice is in **bold**.

| Setting | What it does | Choices |
|---|---|---|
| **Fast forward** | Hold **R2** to speed the game up. | Off, 2x, **3x**, 4x, 5x, As fast as it goes |
| **Rewind** | Hold **L2** to go back in time. | **On**, Off |
| **Save on quit** | Saves your place when you close a game. | **On**, Off |
| **Auto-load** | Picks up from your newest save state when you start a game. | **On**, Off |

## More options

| Setting | What it does | Choices |
|---|---|---|
| **Game Boy Player** | Runs games as if on a GameCube's Game Boy Player. [See below](#game-boy-player). | On, **Off** |
| **Rumble strength** | How hard your device shakes in games that rumble. 0% turns it off. | 0 to 100%, **50%** |
| **Rewind length** | How far back you can go. | 10 s, 15 s, **30 s**, 1, 2, or 5 minutes |
| **Mute while fast forwarding** | No sound while the game is sped up. | **On**, Off |
| **Rewind and fast forward signs** | Shows a small sign while you do either. | **On**, Off |
| **Show FPS** | Shows the frame rate. A GBA runs at about 60. | On, **Off** |
| **Match display rate** | Gets rid of a tiny stutter every few seconds by running the game very slightly faster, in step with your screen. | On, **Off** |
| **Frame buffer** | Smooths out uneven frames. Your button presses take one frame longer to show (about 17 ms). | On, **Off** |
| **Sound delay** | If the sound crackles, raise this. | 32, **64**, 96, 128, or 192 ms |
| **Raise sound delay on dropouts** | Does that for you if the sound keeps cutting out. | **On**, Off |
| **Performance** | Keeps your device running at full speed. It gets warmer, and the battery drains faster. | **Let the system decide**, Max |
| **Faster CPU** | For games that ran slowly on a real GBA. | On, **Off** |

## Game Boy Player

A few GBA games could rumble, but only on a Game Boy Player. To feel it, turn this on and restart the game. It works in **Mario & Luigi: Superstar Saga**, **Pokémon Pinball: Ruby & Sapphire** and **Super Mario Advance 4**. If the game has a rumble option of its own, turn that on too.

Mario & Luigi and Super Mario Advance 4 also switch to darker colors, as they did on a TV.

Games with a motor in the cartridge, like Drill Dozer, rumble without this.

Every game rumbles in short, gentle pulses, because the RG DS Plus can freeze if its motor works too hard.

## Limits

- **Faster CPU** only shows up in games it's been tested with. Right now that's Grand Theft Auto Advance.
- **Performance** isn't there on BananaOS, which takes care of that itself, or where GBA DS isn't allowed to change it. On Android you need version 13 or newer.
- **Frame buffer** is always on when a game uses both screens as one, as it needs it.
- **Match display rate** switches itself off if your device can't keep up.
- The **New 3DS** has no rewind or rumble, and the **web player** has no Rumble strength.
