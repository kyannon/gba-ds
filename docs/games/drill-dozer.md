# Drill Dozer (Screw Breaker: Goushin DoriRureRo in Japan)

| | |
|---|---|
| Releases | `V49E` USA · `V49J` Japan (Screw Breaker: Goushin DoriRureRo) |
| Dumps | `V49E` cartridge `e60ec183` (tested) · `V49J` cartridge `b17532ee` (tested) |
| Profile | `src/profiles.c`: the `V49E` entry |
| Tests | `tests/regress/drill-dozer.json` (`tools/regress.py drill-dozer`) |
| Toggle | `none`: SELECT has one page · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list drill-dozer`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

SELECT opens the Equipment page: the drill bit and type, the gear, energy, chips and the area's name. It is the game's own status screen, so it is on the second screen during play.

## Rules

**DDZ-1. Logo.** The title's lettering with the drill in it, without the bricks, the ™ or the copyright line.

**DDZ-2. In a stage: the Equipment page.** SELECT's page, opened on the hidden copy, whole but for its Help and Back prompts, taken again about once a second and at once as the health changes. Where the game doesn't let SELECT open it (hanging from a wall, a conversation), the last one stays.

**DDZ-3. The health bar leaves the game screen,** as the page has the energy; the gears stay on the game screen, as you shift by them.

**DDZ-4. The player's own menus and conversations.** The last page stays.

**DDZ-5. Logo elsewhere.** The health warning, the title, the files, the trailer and its map of areas.

**DDZ-6. Rumble in short pulses.** The game drives its cartridge's motor by switching it on and off up to 60 times a second. On the device each buzz becomes a few short pulses with a rest between them, as GB-19 says for Game Boy games: handing every switch to the RG DS Plus's motor froze the device. *By hand: with Rumble on, drill for a few minutes.*

## Addresses and how it was checked

A stage is told by the gears, a 32x32 sprite of tile 392 in palette 2 (the layers' settings change after a menu). The page: DISPCNT 0x1741, BG0CNT 0x0700, BG1CNT 0x0605. The health bar is drawn into tiles 370-391. A recording that ended in a freeze had 760 orders to the motor, up to 60 in one second; sent as pulses the same play has 60. The rumble isn't the hidden copy's: only the game's own cartridge reaches the motor. The recorded run (Mittenz, any%, BizHawk 2.1) matches read for read but goes wrong here after the first stage, with a save of zeros and with the run's own states too.

## Not covered yet

- Bosses, and stages where she is out of the dozer.
- The pages of the shop.
- Most of the game: only the first stage and Area 6-1 were looked at.

## For the merge

Changelog line:

- **Drill Dozer** (USA; Screw Breaker in Japan): the Equipment page on the second screen, with your drill, energy and chips.

Wiki, Supported games:

**Drill Dozer (Screw Breaker: Goushin DoriRureRo in Japan)**. SELECT opens the Equipment page: the drill bit and type, the gear, energy, chips and the area's name. It is the game's own status screen, so it is on the second screen during play.
