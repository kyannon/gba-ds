<p align="center"><img src="docs/images/banner.png" width="100%" alt="GBA DS"></p>

# GBA DS

[![Join the GBA DS Discord](https://img.shields.io/badge/Discord-Join%20the%20community-5865F2?logo=discord&logoColor=white)](https://discord.gg/TCVHSkK9wp)

A Game Boy Advance emulator that provides like-native dual-screen support for **over 200** GBA games (and a few Game Boy Color games, too!).

## What does GBA DS do?

It gives GBA games a second screen, which was originally inspired by the DS Castlevania games where you play on one screen, and can see the map or your stats on the other.

GBA DS pulls this off not by porting the games to the Nintendo DS, but by running an extra copy (or more) of the game at once. You play the "real" one while a hidden copy follows along. GBA DS can then use that copy to open the map or the status page, take a picture of it, and display it on the second screen. Your own game never pauses, and nothing gets pressed for you. When the pause menu isn't useful, GBA DS can split up the picture instead, giving the action a full-screen view with health bars, timers, or minimaps on the second screen. (GBA DS can even run games live on both screens – check out the pinball games!)

Everything on the second screen is the game's own art, not something we drew on top. **202 games** are supported so far, plus some official support for translation patches and romhacks. It can run your other GBA or GB/GBC games, too, keeping the other screen blank.

## Why is this different from PokeDaisy or [insert other dual-screen companion app here]?

GBA DS is both better and worse than companion apps: it's more faithful, but less deep. Companion apps like PokeDaisy usually draw their own graphics at a handheld's native high resolution; hook directly into memory addresses to produce detailed guides, maps, and other information; and create custom interactivity with touch buttons or other features. GBA DS sticks to drawing what the GBA game might have drawn if it had a second screen, using only assets already in the game, at a GBA's native resolution.

This has two advantages for development:

1. much less decompilation-level knowledge of a game to make it work
2. the second screen looks like it "belongs" to the GBA game – the fonts, the pixelation, and the art

The trade-off is simple: you get a little less detail in your info screens, but they feel like the game's info screens, not a secondary app.

## OK, so what do games in GBA DS actually look like?

It depends on what kind of game you're playing!

### Metroidvanias

The map you'd normally pause to see is always visible and follows you from room to room as you explore.

<p>
<img src="docs/images/games/metroid-zero-mission.png" width="45%" alt="Metroid: Zero Mission, with the area map on the second screen">
<img src="docs/images/games/castlevania-circle-of-the-moon.png" width="45%" alt="Castlevania: Circle of the Moon, with the castle map on the second screen">
</p>

**[See all 9 Metroidvanias](https://github.com/kyannon/gba-ds/wiki/Metroidvanias)**

### Racing games

The course map, lap, and times move to the second screen, usually with the map at twice its size. Critical info only on the game screen, so you can focus on the open road.

<p>
<img src="docs/images/games/mario-kart-super-circuit.png" width="45%" alt="Mario Kart: Super Circuit, with the course map and top four on the second screen">
<img src="docs/images/games/need-for-speed-most-wanted.png" width="45%" alt="Need for Speed: Most Wanted, with the course map and rev dial on the second screen">
</p>

**[See all 28 racing games](https://github.com/kyannon/gba-ds/wiki/Racing-games)**

### Moved-HUD games

Health bars, scores, lives, and timers leave the game screen and get laid out on the second one. No more enemies hidden behind the score counter.

<p>
<img src="docs/images/games/street-fighter-alpha-3.png" width="45%" alt="Street Fighter Alpha 3, with the health bars, timer, and portraits on the second screen">
<img src="docs/images/games/super-mario-advance-2-super-mario-world.png" width="45%" alt="Super Mario Advance 2: Super Mario World, with the status bar and item box on the second screen">
</p>

**[See all 35 moved-HUD games](https://github.com/kyannon/gba-ds/wiki/Moved-HUD-games)**

### Pinball and extended-view games

True dual-screen play: pinball tables, tennis courts, and Pac-Man arenas stretched across both screens. Both halves are live.

<p>
<img src="docs/images/games/pokemon-pinball-ruby-and-sapphire.png" width="45%" alt="Pokémon Pinball: Ruby & Sapphire, with one table over both screens">
<img src="docs/images/games/muppet-pinball-mayhem.png" width="45%" alt="Muppet Pinball Mayhem, with one table over both screens">
</p>

**[See all 14 pinball and extended-view games](https://github.com/kyannon/gba-ds/wiki/Pinball-and-extended-view-games)**

### And more!

There's more: first-person shooters, role-playing games, strategy games, card games, and others. **[See all 202 compatible games](https://github.com/kyannon/gba-ds/wiki/Compatible-games)**, or read the **[guide to all the features](https://github.com/kyannon/gba-ds/wiki/Features)**.

## How do I get it?

Download the **[latest release](https://github.com/kyannon/gba-ds/releases/latest)**, then follow the guide for what you play on:

- **[Rocknix](https://github.com/kyannon/gba-ds/wiki/Install-on-ROCKNIX)**
- **[BananaOS](https://github.com/kyannon/gba-ds/wiki/Install-on-BananaOS)** (what GBA DS is tested on)
- **[GammaOS](https://github.com/kyannon/gba-ds/wiki/Install-on-GammaOS)**
- **[Android](https://github.com/kyannon/gba-ds/wiki/Install-on-Android)**
- **[RetroArch](https://github.com/kyannon/gba-ds/wiki/RetroArch-core)**
- **[New 3DS](https://github.com/kyannon/gba-ds/wiki/Install-on-Nintendo-3DS)**
- **[Web player](https://github.com/kyannon/gba-ds/wiki/Web-player)**, for iPhone, iPad, and anything else with a browser. There's nothing to download.

You'll need your own games. GBA DS doesn't come with any ROMs or assets of any kind. (Even the logos are pulled from the game at runtime.)

## How did you make it?

Mostly with AI, with many safeguards and a lot of manual review. Claude, Anthropic's AI model, writes nearly all of the code and the nitty-gritty documentation. I review, decide what gets made and how it should work, and I play it until it feels right.

Here's how a change gets made:

1. **I ask for something.** It might be a new game, a fix, or a different look. I usually send save states and screenshots to show what I mean.
2. **I write down how it should work.** Every game has a list of rules in plain words, like "the map stays up while you're in a conversation". These are derived from the initial prompt and instructions, and are formalized in [`docs/games`](docs/games).
3. **Claude takes an initial coding pass, then checks its own work.** It runs GBA DS from a save state, presses the buttons, and looks at pictures of both screens. The initial states come from as much of the game as I can reasonably cover ahead of time – battery saves or save states from my own play are most common – plus GBA DS's own work testing scenarios and manipulating memory in-game to cover more ground. (Think of it like a very clumsy TASbot.)
4. **Regression tests check that nothing else broke.** There are more than 5,300 of them at this point. Each one plays a moment from a game and checks both screens by comparing them against already-approved "golden" pictures. If a single pixel is off where it shouldn't be, the test fails. Each change runs the tests it could affect, and every release runs all of them.
5. **I play it on a real device.** At a minimum, that's an Anbernic RG DS Plus running BananaOS. I'll also frequently test on the web player and on the Android version with a Retroid Pocket Duo Lite. The tests can't tell if a game *feels* right, so I get the last word. If something's off, we go back to step 3.

I can't try every scenario on every device, so sometimes things are marked *preliminary* or *experimental* if my confidence isn't high. I definitely can't promise there are no bugs! If you find one, see the next section.

Two key things that I'll note aren't made by AI:

1. The emulation comes from [mGBA](https://mgba.io), which people have been building for years (the 3DS version uses armGBA).
2. The game's logo, shown on the second screen and in menus, is not in the codebase – it's derived and drawn from your copy of the game when you load it.

Want to dig deeper? Read [what we will and won't put on a second screen](https://github.com/kyannon/gba-ds/wiki/Philosophy), [how the tests work](docs/TESTING.md), [how to add a game](https://github.com/kyannon/gba-ds/wiki/Adding-second-screen-compatibility-for-a-game), or [how to build it yourself](https://github.com/kyannon/gba-ds/wiki/Building).

## I have a problem!

The best thing you can do is make a **bug report** right after it happens:

1. Swipe up from the bottom of the touchscreen and tap the bug. You can also pause and choose **Bug report**.
2. Type what went wrong, if you like, and choose **Done**.
3. Find the ZIP file in GBA DS's `bug-reports` folder and attach it to a **[new issue](https://github.com/kyannon/gba-ds/issues/new)**.

The ZIP has the last ten seconds of your game in it, so we can play back exactly what you saw. Your game itself is never in it. [Here's what is, *if* you're curious](https://github.com/kyannon/gba-ds/wiki/Bug-reports).

If you can't make a report, [open an issue](https://github.com/kyannon/gba-ds/issues) anyway and tell us your device, your GBA DS version, and the game. It's also worth a look at [Troubleshooting](https://github.com/kyannon/gba-ds/wiki/Troubleshooting).

## I have a question!

Ask on **[Discord](https://discord.gg/TCVHSkK9wp)** or in the **[discussions](https://github.com/kyannon/gba-ds/discussions)**. Game requests and ideas are welcome there too.

---

<sub>**The small print.** GBA DS is an independent project. It isn't affiliated with, endorsed by, or sponsored by Nintendo, or by Anbernic, AYN, Retroid, or any other device maker. Game Boy Advance, Nintendo DS, and the names of the games are trademarks of their owners, used here only to say what GBA DS runs. GBA DS includes no games, BIOS files, or other copyrighted game data. Use your own legally obtained copies of your games.</sub>

<sub>GBA DS is free software: you can redistribute it and/or modify it under the terms of the [GNU General Public License](LICENSE), version 3, as published by the Free Software Foundation. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. The parts made by others, including [libmgba](https://github.com/mgba-emu/mgba) (© Jeffrey Pfau, MPL-2.0), keep their own licenses: see [Licenses](https://github.com/kyannon/gba-ds/wiki/Licenses). What GBA DS sends over the network and keeps is on the [Privacy](https://github.com/kyannon/gba-ds/wiki/Privacy) page.</sub>
