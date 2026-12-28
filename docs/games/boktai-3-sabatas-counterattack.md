# Boktai 3: Sabata's Counterattack (Shin Bokura no Taiyou in Japan)

| | |
|---|---|
| Releases | `U33J` Japan, the only one |
| Dumps | `U33J` cartridge `af453162` (tested) |
| Mods | `U33J` English v0.7b `1266101a` (tested) |
| Profile | `src/profiles.c`: the `U33J` entry (`sbd_compose`, Boktai 2's capture; places in `sbdGames`) |
| Tests | `tests/regress/boktai-3-sabatas-counterattack.json` (`tools/regress.py boktai-3-sabatas-counterattack`) |
| Toggle | `none`: the Map is the only picture worth showing, the menu's other pages being interactive (as in Boktai) · GEN-14 |
| Status | first test build |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them. Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused.

Every game also follows the [general rules](README.md#general-rules).

## Why this screen

As in [Boktai 2](boktai-2-solar-boy-django.md): START opens the game's own menu, whose first page is a map of where you are, so that page is the second screen. The LIFE, ENE and SUN gauges stay on the game screen, because you act on them there.

## Rules

**SSC-1. Map.** While you can move Django about, boss fights included, the second screen shows the Map page of START's menu: the floor's map with its marks, Django's face where he is, and the place's name in the bar below. It is taken about once a second, and at once in a new room. Until you find the floor's map, it shows the game's own "unknown" page (不明) with the place's name.

**SSC-2. No prompts.** The menu's title with L and R and its row of dots, "B Back", the "switch map" box and the small arrows at the map's edges are left out. The map shows whole where they were.

**SSC-3. Clock.** The menu's own clock is at the right end of the name bar, where "B Back" was: the digits only, cut from the menu's STATUS page. It is taken about every 30 seconds.

**SSC-4. Last one stays.** In a conversation, a scene, an area's title card, the black between two places, and while the game's own menu is open, the last map stays. Before the first map, the logo.

**SSC-5. Title.** On the title screen, the file menu and the first start's set-up, the second screen shows the logo, and nothing is tried. A new game's opening and its boss have the logo too, as the menu has no Map page yet (SSC-10).

**SSC-6. Logo.** The logo is the title's lettering with its flames and subtitle, without the sky, PUSH START, the copyright line and the TM. The flames' edge is cut by hand (`tools/logo_art.py`), so none of the white sky's pale pixels are left round it.

**SSC-7. Game screen untouched.** Nothing leaves the game screen.

**SSC-8. The sun.** The quick bar has the Sun row (Boktai's BT-9): Dark, -, + and Full change the sunlight the game reads at once, and its SUN gauge follows.

**SSC-9. English patch.** With the English translation (v0.7b) every rule holds, and the logo is the same: the patch leaves the title as it is. The "unknown" page keeps its Japanese words, as the patch leaves them.

**SSC-10. No Map page.** Where the game's menu has no Map page, the second screen shows the logo, not the map of the place before, and nothing is tried: San Miguel's shops and houses, the opening, the last area, the boss missions and the bike race (which has no menu at all).

**SSC-11. Sunrise or sunset.** At the map's top right, the second screen has the time of the next one: the sunset (日の入) by day, the sunrise (日の出) by night. It is the STATUS page's own line, cut out with the page's cream round it; the game has no page with both. It covers that corner of the map, in a box edged as the name bar is (as Boktai 2's, SBD-10). It is taken with the clock, and stays with the map (SSC-4); the "unknown" page has it too. With the English patch the words stay in Japanese, as the patch leaves them.

## Addresses

Boktai 2's engine, at other places (EWRAM):

| What | Where |
|---|---|
| START's menu open (1) | `0x020040B0` |
| Menu not allowed: 0 while you have control, 1 in a boss fight (START still opens the menu), 3 in a conversation, 7 in a scene or a load | `0x020040B2` |
| A game is running (1; 0 on the title and the file menu, a soft reset included), IWRAM | `0x030053D8` |
| A place is loaded (0x34; 0 on the title, in the opening's scenes and for a moment between two places: not used) | `0x020040B8` |
| The menu's page: 0 Map, 1 Items, 2 Valuables, 3 Solar gun, 6 Status, 7 Config, 8 Sleep, 9 Save (4 and 5 not found yet) | `0x02004A68` |
| The menu has a Map page here (1; 0 none), true only while there is a menu | `0x02004A6A` |
| There is a menu (0xFF; 0 between two places, on the title and in the bike race) | `0x020040B3` |
| The scene (word), IWRAM: `0x187D` to `0x18D8` are the bike race's | `0x030039F0` |
| The area, then the room (halfwords) | `0x0203C9AC` |
| The maps you have, a bit each | `0x0203C9B8` |

On the Map page the map is BG1, the title's bar and the name bar BG0, the prompts priority-0 sprites and the map's marks priority 1.

## Reaching a place

The game's decompilation (github.com/moozilla/boktai3-decomp, MIT) lists its 496 scenes and their entrances, and has a battery save from late in the game (`tests/saves/ShinBok2.sav`, level 83). Only addresses and numbers were taken from it. In the harness, on a state from that save:

- `0x0203DA70` (halfword): the entrance; `0x0203CB40` (halfword): the place it leads to; `0x0203C9AC` (halfword): the area (0 prison, 1 Lifeless Town, 2 Ancient Tree, 3 White Forest, 4 Pirate Island, 5 Dark Castle, 6 last area, 9 San Miguel).
- `0x030039F0` and `0x0203C9A4` (words): the scene; then `0x030053E8` (word) = `0x11`, and the game loads it.

All 496 were visited so on Dec 28, 2026: every one where the menu has a Map page and opens gave the right picture, on every floor and in the boss fights tried. In the English patch ten were looked at, for the longest names beside the clock.

## Not covered yet

- Dragging a coffin in Boktai 3: tried in Boktai 2 only (the same engine).
- Playing on from place to place: the places were loaded one by one, not walked to.
- The patch's two optional files (`name_entry.ips`, `menus.ips`): not tried.

## For the merge

**Changelog line:** Boktai 3: Sabata's Counterattack (Shin Bokura no Taiyou in Japan): the map of the floor you're on is on the second screen as you walk about, with Django's place on it, the place's name, the time, and when the sun next rises or sets. The English translation (v0.7b) works too.

**Wiki section:**

### Boktai 3: Sabata's Counterattack (Shin Bokura no Taiyou in Japan)

- **Walking about and fighting, bosses included:** the map from the START menu, with Django's face where you are, the place's name, the time, and the next sunrise (日の出) or sunset (日の入) at the top right. Until you find a floor's map, the game's own "unknown" page.
- **Conversations and the menu:** the last map stays.
- **San Miguel's shops and houses, the last area, the boss missions and the bike race:** the logo, as the game has no map there.
- **Title, set-up, the opening and its boss:** the logo.
- **The sun:** swipe up for the quick bar, and use its Sun row to change the sunlight.
- **English translation (v0.7b):** works the same.
