# Boktai 2: Solar Boy Django (Zoku Bokura no Taiyou in Japan)

| | |
|---|---|
| Releases | `U32E` USA · `U32P` Europe (English, French, German, Italian, Spanish) · `U32J` Japan, first cartridge and Rev 1 |
| Dumps | `U32E` cartridge `e1ffb2d1` (tested) · `U32P` cartridge `748189b5` (tested) · `U32J` cartridge `2804e589` (tested), Rev 1 `71e2cd01` (tested) |
| Profile | `src/profiles.c`: the `U32E` entry (`sbd_compose`; the Map page of START's menu, places in `sbdGames`); variants `U32J` (as `U32E`) and `U32P` (`sbd_eur`) |
| Tests | `tests/regress/boktai-2-solar-boy-django.json` (`tools/regress.py boktai-2-solar-boy-django`) |
| Toggle | `none`: the Map is the only picture worth showing, the menu's other pages being interactive (as in Boktai) · GEN-14 |
| Status | first test build |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them. Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused.

Every game also follows the [general rules](README.md#general-rules).

## Why this screen

START opens the game's own menu, and its first page is a map of where you are. By the [Philosophy](../../wiki/Philosophy.md) that is the second screen: a screen the game already draws, opened on the hidden copy (principles 1, 3 and 4). The LIFE, ENE and SUN gauges stay on the game screen, because you act on them there (principle 2).

## Rules

**SBD-1. Map.** While you can move Django (or Sabata) about, boss fights and dragging a coffin included, the second screen shows the Map page of START's menu: the area's map with its marks, your character's face where you are (Django's, Dark Django's or Sabata's, with the coffin beside it when you drag one), and the area's name in the bar below. It is taken about once a second, and at once in a new area. Where the game has no map for you, it shows the game's own "...UNKNOWN..." page with the area's name.

**SBD-2. No prompts.** The menu's title with L and R, "B Back", the floor switch and the small arrows at the map's edges (they say it scrolls) are left out. The map shows whole where they were.

**SBD-3. Clock.** The menu's own clock is at the right end of the name bar, where "B Back" was: the digits only, cut from the menu's ITEM page. It is taken about every 30 seconds. It is always the time, whichever line you left on the ITEM page.

**SBD-4. Last one stays.** In a conversation, a scene, an area's title card or the black between two places, and while the game's own menu is open, the last map stays. Before the first map, the logo.

**SBD-5. Title.** On the title screen, the file menu and the first start's set-up, the second screen shows the logo, and nothing is tried. Dark Loans' greeting as a saved game loads has the logo too, as there is no map yet.

**SBD-6. Logo.** The logo is the title's lettering with its banner, without the sun, the sky, PUSH START, the copyright line and the TM.

**SBD-7. Game screen untouched.** Nothing leaves the game screen.

**SBD-8. The sun.** The quick bar has the Sun row (Boktai's BT-9): Dark, -, + and Full change the sunlight the game reads at once, and its SUN gauge follows.

**SBD-9. No Map page.** In a place whose menu has no Map page at all, the second screen shows the logo, not the map of the place before, and nothing is tried. (The game can switch the page off anywhere; the only such places found so far are in Boktai 3.)

**SBD-10. Sunrise and sunset.** At the map's top right, the second screen has the times of sunrise and sunset, the sunrise above, as in Boktai (BT-8). They are the ITEM page's own lines (SELECT + A there turns the clock into the sunrise, then the sunset), cut out with the page's cream round them on the hidden copy; your own page keeps the line you left it on. They cover that corner of the map, in a box edged as the name bar is: its dark brown line against the map, then its paler one, copied from the bar. The USA has SUNRISE and SUNSET, Japan 日の出 and 日の入, Europe its little moon and sun. They are taken with the clock, and stay with the map (SBD-4); the "unknown" page has them too.

## Addresses

One engine with Boktai 3. EWRAM, USA and Japan (both cartridges); Europe's are 0x60 further on:

| What | USA, Japan | Europe |
|---|---|---|
| START's menu open (1) | `0x0200381C` | `0x0200387C` |
| Menu not allowed: 0 while you have control, 1 in a boss fight (START still opens the menu), 3 in a conversation, 7 in a scene or a load | `0x0200381E` | `0x0200387E` |
| A game is running (1; 0 on the title and the file menu, a soft reset included), IWRAM | `0x03004788` | the same |
| A place is loaded (0x34; 0 on the title and for a moment between two places: not used) | `0x02003824` | `0x02003884` |
| The menu's page: 0 Map, 1 Item, 2 Valuables, 3 Weapon, 4 Protector, 5 Magic, 6 Status, 7 Config, 8 Sleep, 9 Save (pages not found yet are passed over) | `0x02003D76` | `0x02003DD6` |
| The ITEM page's top line: 0 the time, 1 the sunrise, 2 the sunset (kept after the menu closes) | `0x02006906` | `0x02006EA6` |
| The menu has a Map page here (1; 0 none, SBD-9) | `0x02003D78` | `0x02003DD8` |
| The area, then the room (halfwords) | `0x0203C654` | the same |

The menu opens on the page last used, so the copy turns to the Map the short way round. START does nothing for a moment after a swing, a shot or a roll, so the copy presses it again.

On the Map page the map is BG1, the name bar BG0 (in Europe the title's box too), the prompts are priority-0 sprites and the map's marks priority 1.

The game refreshes its own clock only every few seconds. A state saved at another time of day shows that time until then.

## Reaching a place

The Japanese game's decompilation (github.com/akatsuki105/boktai2, Rev 1) names the script of every map and its entrances. The addresses below are the same in every release; the script numbers are not (USA and Europe agree, Japan's Rev 1 has its own). Only these facts were taken from it. In the harness, on a state from late in the game:

- `0x0203DB86` (halfword): the entrance; `0x0203C642` (halfword): the room it leads to.
- `0x0203C64C` and `0x03002B28` (words): the map's script; then `0x03004798` (word) = `0x11`, and the game loads it.
- `0x0203C650` (halfword): the character. 0 Django, 1 Dark Django, 2 bat, 3 mouse, 5 Sabata.

All 260 maps of Japan's Rev 1 were visited so on Dec 28, 2026: every one where START opens the menu gave the right picture, all five characters, the arena's bosses and a dragged coffin included. The vault, the dream city, the arena and the last dungeon have the game's own "unknown" page.

## Not covered yet

- French, German, Italian and Spanish: the same code, not looked at.
- The bike: Boktai 2 has none on the road; Boktai 3's race is SSC-10's.
- The recorded run of the Japanese game (TASVideos 9369) doesn't play right on the emulator version its file names, even with its light sensor and without the BIOS intro. It goes wrong at the first set-up screens, so it wasn't used.

## For the merge

**Changelog line:** Boktai 2: Solar Boy Django (Zoku Bokura no Taiyou in Japan): the map of the area you're in is on the second screen as you walk about, with Django's place on it, the area's name, the time, and the times of sunrise and sunset.

**Wiki section:**

### Boktai 2: Solar Boy Django (Zoku Bokura no Taiyou in Japan)

- **Walking about and fighting, bosses included:** the map from the START menu, with your character's face where you are, the area's name, the time, and sunrise and sunset at the top right. Where you have no map, the game's own "unknown" page.
- **Conversations, scenes and the menu:** the last map stays.
- **Title and set-up:** the logo.
- **The sun:** swipe up for the quick bar, and use its Sun row to change the sunlight.
