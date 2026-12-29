<p align="center"><img src="docs/images/banner.png" width="100%" alt="GBA DS"></p>

# GBA DS

[![Join the GBA DS Discord](https://img.shields.io/badge/Discord-Join%20the%20community-5865F2?logo=discord&logoColor=white)](https://discord.gg/TCVHSkK9wp)

A Game Boy Advance emulator that provides like-native dual-screen support for GBA games.

## What does GBA DS do?

It gives GBA games a second screen, a bit like the DS Castlevania games: you play on one screen, and the map, your stats or the score sits on the other.

The trick is that GBA DS runs more than one copy of your game at once. You play the real one. A hidden copy follows along behind it, and GBA DS uses that copy to open the map or the status page and take a picture of it for the second screen. Your own game is never paused, and nothing gets pressed for you. In some games there's nothing to open, so GBA DS splits the picture instead: the action goes on one screen and the score, health bars and timer go on the other.

Everything you see on the second screen is the game's own art, not something we drew on top. **201 games** work this way so far, plus some romhacks. Every other GBA game still runs, just on one screen, and so do Game Boy and Game Boy Color games.

## Why is this different from PokeDaisy or [insert other dual-screen companion app here]?

This is both better and worse than companion apps. Companion apps like PokeDaisy are great! They tend to draw their own graphics, hook directly into memory addresses, and create custom interactivity with touch buttons or other features. GBA DS, instead, sticks to drawing what this GBA game might have drawn if it had a second screen, using only assets already in the game. This has two advantages from my point of view:

1. much less decompilation-level knowledge of a game to make it work
2. the second screen looks like it "belongs" to the GBA game — the fonts, the pixelation, and the art

## OK, so what do games in GBA DS actually look like?

It depends on what kind of game you're playing!

### Metroidvanias

The map you'd normally pause to see is always up, and it follows you from room to room.

<p>
<img src="docs/images/games/metroid-zero-mission.png" width="45%" alt="Metroid: Zero Mission, with the area map on the second screen">
<img src="docs/images/games/castlevania-circle-of-the-moon.png" width="45%" alt="Castlevania: Circle of the Moon, with the castle map on the second screen">
</p>

**[See all Metroidvanias](https://github.com/kyannon/gba-ds/wiki/Metroidvanias)**

### Racing games

The course map, lap and times move to the second screen, usually with the map at twice its size. The road is left clear.

<p>
<img src="docs/images/games/mario-kart-super-circuit.png" width="45%" alt="Mario Kart: Super Circuit, with the course map and top four on the second screen">
<img src="docs/images/games/need-for-speed-most-wanted.png" width="45%" alt="Need for Speed: Most Wanted, with the course map and rev dial on the second screen">
</p>

**[See all racing games](https://github.com/kyannon/gba-ds/wiki/Racing-games)**

### Moved-HUD games

Health bars, scores, lives and timers leave the game screen and get laid out on the second one, over art from the game.

<p>
<img src="docs/images/games/street-fighter-alpha-3.png" width="45%" alt="Street Fighter Alpha 3, with the health bars, timer and portraits on the second screen">
<img src="docs/images/games/super-mario-advance-2-super-mario-world.png" width="45%" alt="Super Mario Advance 2: Super Mario World, with the status bar and item box on the second screen">
</p>

**[See all moved-HUD games](https://github.com/kyannon/gba-ds/wiki/Moved-HUD-games)**

### Pinball and extended-view games

The table stretches over both screens, so you can see the ball and the flippers at the same time. Both halves are live. DK: King of Swing, Mario Power Tennis and Pac-Man Collection stretch out the same way.

<p>
<img src="docs/images/games/pokemon-pinball-ruby-and-sapphire.png" width="45%" alt="Pokémon Pinball: Ruby & Sapphire, with one table over both screens">
<img src="docs/images/games/muppet-pinball-mayhem.png" width="45%" alt="Muppet Pinball Mayhem, with one table over both screens">
</p>

**[See all pinball and extended-view games](https://github.com/kyannon/gba-ds/wiki/Pinball-and-extended-view-games)**

There's more: first-person shooters, role-playing games, strategy games, card games and others. **[See every compatible game](https://github.com/kyannon/gba-ds/wiki/Compatible-games)**, or read the **[guide to all the features](https://github.com/kyannon/gba-ds/wiki/Features)**.

## How do I get it?

Download the **[latest release](https://github.com/kyannon/gba-ds/releases/latest)**, then follow the guide for what you play on:

- **[Rocknix](https://github.com/kyannon/gba-ds/wiki/Install-on-ROCKNIX)**
- **[BananaOS](https://github.com/kyannon/gba-ds/wiki/Install-on-BananaOS)** (what GBA DS is tested on)
- **[GammaOS](https://github.com/kyannon/gba-ds/wiki/Install-on-GammaOS)**
- **[Android](https://github.com/kyannon/gba-ds/wiki/Install-on-Android)**
- **[RetroArch](https://github.com/kyannon/gba-ds/wiki/RetroArch-core)**
- **[New 3DS](https://github.com/kyannon/gba-ds/wiki/Install-on-Nintendo-3DS)**
- **[Web player](https://github.com/kyannon/gba-ds/wiki/Web-player)**, for iPhone, iPad and anything else with a browser. There's nothing to download.

You'll need your own games. GBA DS doesn't come with any.

## How did you make it?

Mostly with AI, and with a lot of checking. Claude, Anthropic's AI model, writes nearly all of the code and the documentation. I decide what gets made and how it should work, and I play it.

Here's how a change gets made:

1. **I ask for something.** It might be a new game, a fix or a different look. I usually send save states and screenshots to show what I mean.
2. **We write down how it should work.** Every game has a list of rules in plain words, like "the map stays up while you're in a conversation". They're all in [`docs/games`](docs/games).
3. **Claude writes it, then checks its own work.** It runs GBA DS from a save state, presses the buttons, and looks at pictures of both screens.
4. **The tests check that nothing else broke.** There are more than 5,200 of them. Each one plays a moment from a game and checks both screens, usually by comparing them with pictures we've already approved. If a single pixel is off where it shouldn't be, the test fails. Each change runs the tests it could affect, and every release runs all of them.
5. **I play it on a real device.** That's an Anbernic RG DS Plus running BananaOS. The tests can't tell you if a game feels right, so I have the last word. When something's off, it goes back to step 3.

I can't try everything on every device, so anything that hasn't had that kind of testing is marked *experimental*. I also can't promise there are no bugs. If you find one, see the next section.

Two things aren't made by AI. The emulation comes from [mGBA](https://mgba.io), which people have been building for years (the 3DS version uses armGBA). The art on the second screen comes out of your own copy of the game.

Want to dig deeper? Read [what we will and won't put on a second screen](https://github.com/kyannon/gba-ds/wiki/Philosophy), [how the tests work](docs/TESTING.md), [how to add a game](https://github.com/kyannon/gba-ds/wiki/Adding-second-screen-compatibility-for-a-game) or [how to build it yourself](https://github.com/kyannon/gba-ds/wiki/Building).

## I have a problem!

The best thing you can do is make a **bug report** right after it happens:

1. Swipe up from the bottom of the touchscreen and tap the bug. You can also pause and choose **Bug report**.
2. Type what went wrong, if you like, and choose **Done**.
3. Find the ZIP file in GBA DS's `bug-reports` folder and attach it to a **[new issue](https://github.com/kyannon/gba-ds/issues/new)**.

The ZIP has the last ten seconds of your game in it, so we can play back exactly what you saw. Your game itself is never in it. [Here's what is](https://github.com/kyannon/gba-ds/wiki/Bug-reports).

If you can't make a report, [open an issue](https://github.com/kyannon/gba-ds/issues) anyway and tell us your device, your GBA DS version and the game. It's also worth a look at [Troubleshooting](https://github.com/kyannon/gba-ds/wiki/Troubleshooting).

## I have a question!

Ask on **[Discord](https://discord.gg/TCVHSkK9wp)** or in the **[discussions](https://github.com/kyannon/gba-ds/discussions)**. Game requests and ideas are welcome there too.

---

<sub>**The small print.** GBA DS is an independent project. It isn't affiliated with, endorsed by or sponsored by Nintendo, or by Anbernic, AYN, Retroid or any other device maker. Game Boy Advance, Nintendo DS and the names of the games are trademarks of their owners, used here only to say what GBA DS runs. GBA DS includes no games, BIOS files or other copyrighted game data. Use your own legally obtained copies of your games.</sub>

<sub>GBA DS is free software: you can redistribute it and/or modify it under the terms of the [GNU General Public License](LICENSE), version 3, as published by the Free Software Foundation. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. The parts made by others, including [libmgba](https://github.com/mgba-emu/mgba) (© Jeffrey Pfau, MPL-2.0), keep their own licenses: see [Licenses](https://github.com/kyannon/gba-ds/wiki/Licenses). What GBA DS sends over the network and keeps is on the [Privacy](https://github.com/kyannon/gba-ds/wiki/Privacy) page.</sub>
