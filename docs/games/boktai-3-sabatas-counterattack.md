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

**SSC-1. Map.** While you can move Django about, fights included, the second screen shows the Map page of START's menu: the floor's map with its marks, Django's face where he is, and the place's name in the bar below. It is taken about once a second, and at once in a new room. Until you find the floor's map, it shows the game's own "unknown" page (不明) with the place's name.

**SSC-2. No prompts.** The menu's title with L and R and its row of dots, "B Back", the "switch map" box and the small arrows at the map's edges are left out. The map shows whole where they were.

**SSC-3. Clock.** The menu's own clock is at the right end of the name bar, where "B Back" was: the digits only, cut from the menu's ITEMS page. It is taken about every 30 seconds.

**SSC-4. Last one stays.** In a conversation, a scene, an area's title card, the black between two places or a fight where START does nothing, and while the game's own menu is open, the last map stays. Before the first map, the logo: so the opening boss, where START does nothing, has the logo, and no capture is tried there.

**SSC-5. Title.** On the title screen, the file menu and the first start's set-up, the second screen shows the logo, and nothing is tried. A new game's opening has the logo too, as there is no map yet.

**SSC-6. Logo.** The logo is the title's lettering with its flames and subtitle, without the sky, PUSH START, the copyright line and the TM. The flames' edge is cut by hand (`tools/logo_art.py`), so none of the white sky's pale pixels are left round it.

**SSC-7. Game screen untouched.** Nothing leaves the game screen.

**SSC-8. The sun.** The quick bar has the Sun row (Boktai's BT-9): Dark, -, + and Full change the sunlight the game reads at once, and its SUN gauge follows.

**SSC-9. English patch.** With the English translation (v0.7b) every rule holds, and the logo is the same: the patch leaves the title as it is. The "unknown" page keeps its Japanese words, as the patch leaves them.

## Addresses

Boktai 2's engine, at other places (EWRAM):

| What | Where |
|---|---|
| START's menu open (1) | `0x020040B0` |
| Menu not allowed: bits set in a conversation, a load, the opening boss (1); 0 while you have control | `0x020040B2` |
| A game is running (1; 0 on the title and the file menu, a soft reset included), IWRAM | `0x030053D8` |
| A place is loaded (0x34; 0 on the title, in the opening's scenes and for a moment between two places: not used) | `0x020040B8` |
| The menu's page: 0 Map, 1 Items, 2 Valuables, 3 Solar gun, 6 Status, 7 Config, 8 Sleep, 9 Save (4 and 5 not found yet) | `0x02004A68` |
| The area, then the room (halfwords) | `0x0203C9AC` |
| The maps you have, a bit each | `0x0203C9B8` |

On the Map page the map is BG1, the title's bar and the name bar BG0, the prompts priority-0 sprites and the map's marks priority 1.

## Not covered yet

- Anything past the Sealed Prison's first two floors: the towns, the bike, Sabata's own parts, the transformations, later bosses. SSC-1 takes the map wherever START opens the menu, and SSC-4 covers the rest.
- A map found in play: the cases with a map have its "owned" bits set by hand on real play, since the first one wasn't reached. The pictures are the game's own.
- The patch's two optional files (`name_entry.ips`, `menus.ips`): not tried.

## For the merge

**Changelog line:** Boktai 3: Sabata's Counterattack (Shin Bokura no Taiyou in Japan): the map of the floor you're on is on the second screen as you walk about, with Django's place on it, the place's name and the time. The English translation (v0.7b) works too.

**Wiki section:**

### Boktai 3: Sabata's Counterattack (Shin Bokura no Taiyou in Japan)

- **Walking about and fighting:** the map from the START menu, with Django's face where you are, the place's name and the time. Until you find a floor's map, the game's own "unknown" page.
- **Conversations and the menu:** the last map stays.
- **Title, set-up, the opening and its boss:** the logo.
- **The sun:** swipe up for the quick bar, and use its Sun row to change the sunlight.
- **English translation (v0.7b):** works the same.
