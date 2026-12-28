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

**SBD-1. Map.** While you can move Django about, fights included, the second screen shows the Map page of START's menu: the area's map with its marks, Django's face where he is, and the area's name in the bar below. It is taken about once a second, and at once in a new area. Where the game has no map for you, it shows the game's own "...UNKNOWN..." page with the area's name.

**SBD-2. No prompts.** The menu's title with L and R, "B Back", the floor switch and the small arrows at the map's edges (they say it scrolls) are left out. The map shows whole where they were.

**SBD-3. Clock.** The menu's own clock is at the right end of the name bar, where "B Back" was: the digits only, cut from the menu's ITEM page. It is taken about every 30 seconds.

**SBD-4. Last one stays.** In a conversation, a scene, an area's title card or the black between two places, and while the game's own menu is open, the last map stays. Before the first map, the logo.

**SBD-5. Title.** On the title screen, the file menu and the first start's set-up, the second screen shows the logo, and nothing is tried. Dark Loans' greeting as a saved game loads has the logo too, as there is no map yet.

**SBD-6. Logo.** The logo is the title's lettering with its banner, without the sun, the sky, PUSH START, the copyright line and the TM.

**SBD-7. Game screen untouched.** Nothing leaves the game screen.

**SBD-8. The sun.** The quick bar has the Sun row (Boktai's BT-9): Dark, -, + and Full change the sunlight the game reads at once, and its SUN gauge follows.

## Addresses

One engine with Boktai 3. EWRAM, USA and Japan (both cartridges); Europe's are 0x60 further on:

| What | USA, Japan | Europe |
|---|---|---|
| START's menu open (1) | `0x0200381C` | `0x0200387C` |
| Menu not allowed: bits set in a conversation, a scene, a load; 0 while you have control | `0x0200381E` | `0x0200387E` |
| A game is running (1; 0 on the title and the file menu, a soft reset included), IWRAM | `0x03004788` | the same |
| A place is loaded (0x34; 0 on the title and for a moment between two places: not used) | `0x02003824` | `0x02003884` |
| The menu's page: 0 Map, 1 Item, 2 Valuables, 3 Weapon, 4 Protector, 5 Magic, 6 Status, 7 Config, 8 Sleep, 9 Save (pages not found yet are passed over) | `0x02003D76` | `0x02003DD6` |
| The area, then the room (halfwords) | `0x0203C654` | the same |

The menu opens on the page last used, so the copy turns to the Map the short way round. START does nothing for a moment after a swing, a shot or a roll, so the copy presses it again.

On the Map page the map is BG1, the name bar BG0 (in Europe the title's box too), the prompts are priority-0 sprites and the map's marks priority 1.

The game refreshes its own clock only every few seconds. A state saved at another time of day shows that time until then.

## Not covered yet

- Bosses, dragging a coffin, the bike and Django's dark forms: not reached. SBD-1 takes the map wherever START opens the menu, and SBD-4 covers the rest.
- Japan past the opening valley, which has no map yet: Japan's cases show the "unknown" page only.
- French, German, Italian and Spanish: the same code, not looked at.
- A floor switch on a map with several floors: left out by the same rule as the other prompts, but no such map was reached.
- The recorded run of the Japanese game (TASVideos 9369) doesn't play right on the emulator version its file names, even with its light sensor and without the BIOS intro. It goes wrong at the first set-up screens, so it wasn't used.

## For the merge

**Changelog line:** Boktai 2: Solar Boy Django (Zoku Bokura no Taiyou in Japan): the map of the area you're in is on the second screen as you walk about, with Django's place on it, the area's name and the time.

**Wiki section:**

### Boktai 2: Solar Boy Django (Zoku Bokura no Taiyou in Japan)

- **Walking about and fighting:** the map from the START menu, with Django's face where you are, the area's name and the time. Where you have no map, the game's own "unknown" page.
- **Conversations, scenes and the menu:** the last map stays.
- **Title and set-up:** the logo.
- **The sun:** swipe up for the quick bar, and use its Sun row to change the sunlight.
