"""Rule fixes found in the commit history, classified by hand (Nov 30, 2026).

Each entry: commit -> (rules file slug, detection method that failed, how it failed).
Read from every non-merge commit that touched src/profiles.c with a fix-like
message (tools/rulerisk/mine.py lists the candidates); new games, owner's
changes of mind, refactors and visual polish are left out. Where a commit fixed
two things, the main one is listed, plus extra entries keyed "hash/2".

Methods (what a rule leaned on):
  RAM    a RAM byte / word read as the game's mode, scene or flag (MemProbe on 0x02/0x03)
  REG    display registers read as a signature (DISPCNT, BGxCNT exact values)
  PIX    screen pixels / colours / "enough non-black pixels" on the captured picture
  OAM    sprite rules: tiles, palettes, priority, position boxes
  GEO    fixed geometry: rows, rects, crops, which BG layer holds what
  MAC    the hidden copy's button macro: menu order, cursor, starting state
  TIM    timing: settle, grace periods, the frame a picture is taken, debounce
  VIRT   values derived from memory structures (pointers, process lists)
  COPY   live copies (twins, climb, worker copies) and their camera / tiles
  LOGO   the title logo's extraction recipe

Failure modes:
  OVERLOAD   the value / shape also occurs in another context (false positive)
  INCOMPLETE the target context has a value never seen in the tests (false negative)
  WRONGVAR   the location isn't what it was taken for (scratch, DMA count, sprite slot)
  STICKY     the value stays set after its first use (first battle, story progress)
  REGION     another release keeps it elsewhere / lays it out otherwise
  RANGE      a box, row or tile range one step too tight
  RACE       a frame or two early / late, a transient missed, a grace too short
  NAV        the macro's assumption about menus, cursor or save didn't hold
  EXACT      an exact match where part of the value varies harmlessly
  CONTENT    depends on what the player has (party, save, weather, animation, colour patch)

FIX_DETAIL (from Dec 7, 2026, optional per fix): the rule it fixed and how it fixed it.
  rule   the rule ID (MGA-3...), with the part of it after a slash when a rule says several
         things (MGA-2/strokes): a later fix of the same rule (and part) makes this one fragile
  fix    "sturdy": the rule now leans on something sturdier (the game's own state for the
         thing shown, another method, look-alikes told apart by priority or shape);
         "patch": the same method widened, narrowed or extended (a box made bigger, one more
         value, a longer grace). Without it the failure mode decides: WRONGVAR, STICKY and NAV
         fixes are sturdy, the others patches (fix_kind in rule_risk.py).
"""

FIXES = {
	"104b742f": ("madden-nfl-2005", "RAM", "INCOMPLETE"),  # device: a play from a formation's lower rows, an empty field
	"104b742f/2": ("madden-nfl-2005", "PIX", "OVERLOAD"),  # tests: light parts of the see-through bar taken for the name
	"8f924e57": ("doom", "MAC", "INCOMPLETE"),  # device: the PC conversion's run button with a sidestep changes weapon
	"8a930809": ("doom-ii", "MAC", "INCOMPLETE"),  # tests, after Doom's: the door button with a sidestep changes weapon
	"f20bcead": ("doom", "MAC", "INCOMPLETE"),  # device: a pick-up's message on the map as well as the game screen
	"f20bcead/2": ("doom", "TIM", "RACE"),  # device: the menu's logo in the rows over the view, opened as a view was begun
	"7350e1bb": ("doom-ii", "TIM", "RACE"),  # tests: the rows a view behind right by a wall, and for a view after a menu
	"cf84558b": ("duke-nukem-advance", "GEO", "INCOMPLETE"),  # device: old pieces of picture where the HUD was: the game draws no view under it
	"d61d647d": ("ecks-vs-sever", "RAM", "INCOMPLETE"),  # device: QUIT GAME from the pause: the HUD back on the game screen through the fade; a mission's start and end too
	"45f72b5b": ("ballistic-ecks-vs-sever", "OAM", "INCOMPLETE"),  # device: the ! beside the health dial left on the game screen
	"651130c2": ("007-nightfire", "TIM", "INCOMPLETE"),  # device: the page stays lit as the game fades out on a death
	"651130c2/2": ("007-nightfire", "RAM", "WRONGVAR"),  # device: found in the same recording: a mission's second area taken for a pause: old objectives
	"3a3a9287": ("doom-ii", "RAM", "WRONGVAR"),  # tests: the level told by a word left on the stack: two of three ways in showed the logo
	"40f29d81": ("007-nightfire", "RAM", "WRONGVAR"),  # tests: the pause's word is there now and then in play
	"6e6a199e": ("jurassic-park-iii-island-attack", "OAM", "RANGE"),  # device: the item box slides in from the side: matched only at its place
	"77c17949": ("jurassic-park-iii-island-attack", "TIM", "RACE"),  # device: the HUD known only once its sprites are drawn: one frame late
	"4ddddaa3": ("jurassic-park-iii-island-attack", "GEO", "RANGE"),  # device: the box that takes the TM off the logo was too large
	"3bb27636": ("tmnt", "GEO", "OVERLOAD"),  # device: HITS, GOOD! and GO! are on the HUD's own layer
	"3bb27636/2": ("tmnt", "REG", "RACE"),  # device: the pause turns the HUD's layer off: the split off and on, a frame late
	"676322ba": ("tmnt", "GEO", "RANGE"),  # device: the gauge is a row taller than its box
	"676322ba/2": ("tmnt", "OAM", "INCOMPLETE"),  # device: the points by the score are sprites with no rule
	"fdb65322": ("lilo-and-stitch-2", "GEO", "OVERLOAD"),  # device: a conversation is on the HUD's own layer
	"b2cc498f": ("lilo-and-stitch-2", "GEO", "INCOMPLETE"),  # device: an ally's face and health bar had no place: cut in three, the face left behind
	"b2cc498f/2": ("lilo-and-stitch-2", "REG", "INCOMPLETE"),  # device: the map between levels told by the register of a layer that's off there
	"acfe49f4": ("lilo-and-stitch-2", "GEO", "INCOMPLETE"),  # device: their counts and pictures at the top right had no place: cut, over the health bar
	"476918a9": ("lilo-and-stitch", "TIM", "RACE"),  # device: the sprites go before the fade does: the HUD off, the logo up
	"e54fa647": ("lilo-and-stitch", "TIM", "RACE"),  # device: the HUD known only once its sprites are drawn: one frame late
	"0a8ab1e4": ("klonoa-empire-of-dreams", "REG", "INCOMPLETE"),  # device: the split went off as the pause's menu moved
	"3f76afcc": ("klonoa-empire-of-dreams", "REG", "INCOMPLETE"),  # device: the strip's window has its blending off round a sign
	"1e0bab3c": ("klonoa-empire-of-dreams", "GEO", "INCOMPLETE"),  # device: the planks' picture never emptied, the old ones under the new once the patch is switched on
	"bad38de0": ("go-go-beckham", "REG", "INCOMPLETE"),  # device: the fades are the whole palette's, to white: not read
	"d649fb9b": ("drill-dozer", "GEO", "RANGE"),  # device: the Help prompt's paint box reached into the Chips label
	"d649fb9b/2": ("drill-dozer", "TIM", "INCOMPLETE"),  # device: the motor switched up to 60 times a second: the device froze
	"e17b0fff": ("astro-boy-omega-factor", "GEO", "RANGE"),  # device: the HUD a few rows down: the portrait looked cut off
	"e17b0fff/2": ("astro-boy-omega-factor", "OAM", "INCOMPLETE"),  # device: the pause told by CONTINUE's last letter: RETRY chosen, the HUD dimmed
	"0da947ad": ("astro-boy-omega-factor", "TIM", "RACE"),  # tests: the HUD slides in: three frames of it on the game screen, now one
	"c9b28e6b": ("sigma-star-saga", "REG", "INCOMPLETE"),  # device: the map opening and closing fades by the palette, the logo by its own time
	"c9b28e6b/2": ("sigma-star-saga", "TIM", "RACE"),  # tests: the strip on the game screen for a frame after a save
	"611f3a35": ("sigma-star-saga", "REG", "INCOMPLETE"),  # device: a battle lost goes to white by the palette, the second screen stayed
	"611f3a35/2": ("sigma-star-saga", "TIM", "RACE"),  # tests: a still title loaded from a state kept the strip's black rows
	"b2d9d61b": ("need-for-speed-underground-2", "GEO", "INCOMPLETE"),  # device (the owner, Dec 28, a bug report): a drift event's total moved away from the edge its box hangs from
	"5a136019": ("need-for-speed-underground-2", "TIM", "RACE"),  # device (the owner, Dec 28, eight driving games 1): the same as Underground's
	"f7c3dc47": ("yggdra-union", "MAC", "STICKY"),  # device: kept pages empty on a second start in the same run: black
	"d40e8cc7": ("yggdra-union", "REG", "INCOMPLETE"),  # device: the intro fades by a few colours at a time, with no register: the logo stayed lit
	"503980bf": ("riviera-the-promised-land", "MAC", "STICKY"),  # device: kept pages empty on a second start in the same run: black
	"503980bf/2": ("riviera-the-promised-land", "TIM", "RACE"),  # device: the little map on the game screen for a frame as a screen closes
	"eaeb23e8": ("riviera-the-promised-land", "LOGO", "CONTENT"),  # device: the title's lettering cut out of a painting looked rough
	"eaeb23e8/2": ("riviera-the-promised-land", "REG", "INCOMPLETE"),  # device: SELECT's menu took the map for the logo
	"0afc6066": ("cima-the-enemy", "TIM", "RACE"),  # device: the name and the bar on the game screen for a frame as the party screen closes
	"bf6b9bb7": ("cima-the-enemy", "PIX", "INCOMPLETE"),  # device: an item's description changes the party screen's frame: read as closed
	"b3211995": ("sabre-wulf", "OAM", "INCOMPLETE"),  # device: the armor and coins the game shows in play had no rule
	"b3211995/2": ("sabre-wulf", "REG", "INCOMPLETE"),  # device: a fade by the whole palette: not followed
	"b3211995/3": ("sabre-wulf", "OAM", "REGION"),  # tests: French and German: Silver's name is elsewhere: no page
	"4f4e76cf": ("the-simpsons-road-rage", "GEO", "RANGE"),  # device (the owner, Dec 28, eight driving games 2): "AVERAGE +$50" cut at the face's box, which took in the strip beside it
	"ea3017a2": ("the-simpsons-road-rage", "OAM", "RANGE"),  # device (the owner, Dec 28, eight driving games 1): part of the big arrow taken with the moved pieces
	"ea3017a2/2": ("the-simpsons-road-rage", "LOGO", "INCOMPLETE"),  # device (the owner, Dec 28, eight driving games 1): the logo cut from the title, where Homer covers part of it
	"531caf51": ("need-for-speed-most-wanted", "TIM", "RACE"),  # device (the owner, Dec 28, eight driving games 1): the same as Underground's
	"da44b9ed": ("need-for-speed-underground", "TIM", "RACE"),  # device (the owner, Dec 28, eight driving games 1): the moved figures on the game screen for a few frames as the pause page opens
	"311765cb": ("driv3r", "OAM", "RANGE"),  # device (the owner, Dec 28, eight driving games 2): the minimap sliding in from past where it was looked for
	"caffce00": ("driv3r", "TIM", "RACE"),  # device (the owner, Dec 28, eight driving games 1): the minimap on the game screen for a frame as a level loads and after a pause
	"caffce00/2": ("driv3r", "TIM", "INCOMPLETE"),  # device (the owner, Dec 28, eight driving games 1): the crosshair closing to black not followed
	"b0e64b70": ("sonic-advance", "OAM", "INCOMPLETE"),  # tests: four TASes played here: the lives' face matched in Sonic's palette only: the others' left on the game screen
	"b0e64b70/2": ("sonic-advance", "PIX", "INCOMPLETE"),  # tests: the same runs: a card skipped half way kept with its names cut off
	"b0e64b70/3": ("sonic-advance", "OAM", "STICKY"),  # tests: the same runs: a card skipped at once: the last act's stays in the next zone
	"b0e64b70/4": ("sonic-advance", "TIM", "RACE"),  # tests: the same runs: a leaving card's sprites drawn at the HUD's places for a frame
	"b0e64b70/5": ("castlevania-harmony-of-dissonance", "RAM", "STICKY"),  # tests: a whole TAS played here: the last map over the title, the menus and the credits
	"b0e64b70/6": ("castlevania-circle-of-the-moon", "RAM", "STICKY"),  # tests: found beside it: the last map after a reset or GAME OVER
	"b0e64b70/7": ("castlevania-aria-of-sorrow", "RAM", "STICKY"),  # tests: found beside it: the last map back at the title
	"ba68f2de": ("castlevania-circle-of-the-moon", "RAM", "INCOMPLETE"),  # tests: a whole TAS played here: the last map through the closing scene, the castle fallen
	"ba68f2de/2": ("castlevania-harmony-of-dissonance", "RAM", "INCOMPLETE"),  # tests: found beside it: the same through its closing scene
	"7a8a64e3": ("castlevania-aria-of-sorrow", "RAM", "INCOMPLETE"),  # tests: a whole TAS played here: the last map through the closing scene
	"d818f0e0": ("dragon-ball-z-buus-fury", "RAM", "STICKY"),  # tests: a whole TAS played here: the last map over the chapters' cards, the credits and the title
	"d818f0e0/2": ("dragon-ball-z-buus-fury", "RAM", "STICKY"),  # tests: the same run: the last map through scenes set in another place
	"d818f0e0/3": ("dragon-ball-z-buus-fury", "RAM", "OVERLOAD"),  # tests: the same run: rooms with flying's number brought the logo up in play
	"d818f0e0/4": ("dragon-ball-z-buus-fury", "TIM", "INCOMPLETE"),  # tests: the same run: the map up to 8 seconds late after a conversation, its failed tries backing off
	"53c98a6b": ("dragon-ball-z-buus-fury", "TIM", "INCOMPLETE"),  # device: the map lit while the game fades to its Game Over
	"b0d0f2b4": ("dragon-ball-z-legacy-of-goku-2", "PIX", "INCOMPLETE"),  # device: no fade to black or white followed while the map or the Status page is up
	"b0d0f2b4/2": ("dragon-ball-z-legacy-of-goku-2", "RAM", "STICKY"),  # tests: the owner's session played here: the last page over the title after a Game Over, and in scenes elsewhere
	"b0d0f2b4/3": ("dragon-ball-z-legacy-of-goku-2", "TIM", "INCOMPLETE"),  # tests: the same session: the page up to 8 seconds late after a text box
	"b0d0f2b4/4": ("dragon-ball-z-buus-fury", "PIX", "INCOMPLETE"),  # tests: the recorded run looked at again: no fade to white followed, nor an ordinary door's to black
	"4cea0f3d": ("dragon-ball-z-legacy-of-goku-2", "REG", "INCOMPLETE"),  # tests: a whole TAS played here: no page taken in areas with a layer off: another fighter's Status through a boss fight
	"4cea0f3d/2": ("dragon-ball-z-buus-fury", "REG", "INCOMPLETE"),  # tests: found beside it: the same areas there
	"4cea0f3d/3": ("dragon-ball-z-legacy-of-goku-2", "RAM", "OVERLOAD"),  # tests: the same run: a forest with flying's number brought the logo up in play
	"4cea0f3d/4": ("dragon-ball-z-legacy-of-goku-2", "PIX", "INCOMPLETE"),  # tests: the same run: white late or only in part, judged by a colour not in view
	"78109018": ("golden-sun-2", "RAM", "WRONGVAR"),  # tests: a state made in a house: the byte for the menu's screens stays 0 in most places: no Status there, in every release
	"6e6b8f5f": ("boktai-2-solar-boy-django", "MAC", "INCOMPLETE"),  # tests: the ITEM page keeps the line it was left on (SELECT + A): the clock would have been the sunrise or sunset time
	"b9ded35d": ("boktai-2-solar-boy-django", "RAM", "INCOMPLETE"),  # tests: every map visited: the menu's lock byte is 1 in a boss fight, where START still opens it: the last room's map stayed up
	"e1632c6b": ("boktai-3-sabatas-counterattack", "RAM", "INCOMPLETE"),  # tests: every scene visited: the same in its boss fights
	"e1632c6b/2": ("boktai-3-sabatas-counterattack", "RAM", "INCOMPLETE"),  # tests: the same visit: places whose menu has no Map page (San Miguel, the last area, the bike race): the last dungeon's map stayed up
	"c5e7c3c7": ("road-trip-shifting-gears", "GEO", "RANGE"),  # device (the owner, Dec 28, eight driving games 1): the third lap time cut between the screens: the moved box held two rows
	"c5e7c3c7/2": ("road-trip-shifting-gears", "REG", "OVERLOAD"),  # device (the owner, Dec 28, eight driving games 1): the results taken for a race and cut up
	"c5e7c3c7/3": ("road-trip-shifting-gears", "TIM", "INCOMPLETE"),  # device (the owner, Dec 28, eight driving games 1): the opening's fades to white not followed
	"563c5bf0": ("super-mario-advance-3", "REG", "INCOMPLETE"),  # tests: a whole TAS played here: a giant boss on the scenery's layer: grey behind the status screen
	"563c5bf0/2": ("super-mario-advance-3", "RAM", "INCOMPLETE"),  # tests: the same run: the last level's status on the world's panel, and into the next level when the page wasn't ready
	"563c5bf0/3": ("mario-and-luigi-superstar-saga", "REG", "INCOMPLETE"),  # tests: a whole TAS played here: scenery on the plain backdrop colour: black holes
	"563c5bf0/4": ("mario-and-luigi-superstar-saga", "REG", "INCOMPLETE"),  # tests: the same run: the last battle's scenery as the next one's star clears
	"563c5bf0/5": ("mario-and-luigi-superstar-saga", "RAM", "INCOMPLETE"),  # tests: the same run: Bros. Info through the credits
	"563c5bf0/6": ("golden-sun", "RAM", "WRONGVAR"),  # tests: a whole TAS played here: the byte for the menu's screens holds other things on the world map: no Status there, in every release
	"563c5bf0/7": ("golden-sun", "REG", "INCOMPLETE"),  # tests: the same run: the last Status after a reset and in the credits
	"563c5bf0/8": ("golden-sun", "RAM", "INCOMPLETE"),  # tests: the same run: a Djinni's own battle reads as walking about
	"563c5bf0/9": ("golden-sun", "RAM", "INCOMPLETE"),  # tests: the same run: the battle's Status kept after fleeing
	"563c5bf0/10": ("golden-sun", "MAC", "INCOMPLETE"),  # tests: found beside it: the party menu's cursor on Flee: no Status
	"563c5bf0/11": ("golden-sun-2", "RAM", "INCOMPLETE"),  # tests: found beside it: the battle's Status kept after the battle
	"116eefe0": ("tekken-advance", "TIM", "INCOMPLETE"),  # device: the game cuts to black round its title cards with no fade: the second screen stayed lit
	"f5b49866": ("super-monkey-ball-jr", "REG", "INCOMPLETE"),  # tests: a TAS on its own core: a preview skipped while the floor loads: a close-up of the floor kept for the whole floor
	"ed23ec8f": ("river-city-ransom-ex", "REG", "OVERLOAD"),  # device: the game's fade registers run on an empty, black screen after the ATLUS logo: the second screen lit up and went out again
	"e79cc395": ("sonic-advance-3", "REG", "INCOMPLETE"),  # tests: a whole TAS played here: four boss fights' display has other layers on: the logo, the HUD on the game screen
	"38733a50": ("hamtaro-ham-ham-games", "REG", "INCOMPLETE"),  # device (the owner's notes, Dec 28, side build 1): the medal table stayed lit as the game faded to black at a door
	"38733a50/2": ("hamtaro-ham-ham-games", "OAM", "OVERLOAD"),  # tests (Dec 28): the empty sprite list as the game starts taken for an event's figures
	"e79cc395/2": ("sonic-advance-3", "OAM", "OVERLOAD"),  # tests: the same run: a special key in an act is the hubs' key icon: a hub's layout
	"e79cc395/3": ("crash-bandicoot-the-huge-adventure", "TIM", "RACE"),  # tests: a whole TAS played here: the level's page over the Warp Room for up to half a second
	"e79cc395/4": ("crash-bandicoot-the-huge-adventure", "REG", "INCOMPLETE"),  # tests: found beside it: WARP ROOM from the pause: the page on the black between
	"e79cc395/5": ("crash-bandicoot-2-n-tranced", "TIM", "RACE"),  # tests: the same as The Huge Adventure's
	"e79cc395/6": ("crash-bandicoot-2-n-tranced", "REG", "INCOMPLETE"),  # tests: the same as The Huge Adventure's
	"0da02fd6": ("hamtaro-rainbow-rescue", "REG", "INCOMPLETE"),  # device (the owner's notes, Dec 28, side build 1): the logo stayed lit through the fades to white as the game starts
	"e79cc395/7": ("super-monkey-ball-jr", "RAM", "WRONGVAR"),  # tests: a TAS that goes wrong here: the "mode" wanders in play, 0 for up to 50 frames: the preview gone
	"a5baab78": ("super-mario-advance-2", "RAM", "INCOMPLETE"),  # device: a beaten castle's own fade (mode 0x28) not held: the bar back on the game screen for it, in every release
	"bb8e87bf": ("super-mario-advance-2", "REG", "REGION"),  # tests: a whole TAS played here (Dec 26): BG0's screen block 0x10 lower in Japan, and another value in Bowser's fight: the bar back on the game screen
	"bb8e87bf/2": ("super-mario-advance-2", "GEO", "OVERLOAD"),  # tests: the same run: some levels have ground on the scenery's layer: told by the game's own kind of level
	"bb8e87bf/3": ("super-mario-advance-2", "PIX", "OVERLOAD"),  # tests: the same run: a message box opening taken for a wipe: a hole in the second screen
	"dac22297": ("hamtaro-ham-ham-heartbreak", "REG", "INCOMPLETE"),  # tests (Dec 28): Rainbow Rescue's fault, looked for here too
	"bb8e87bf/4": ("super-mario-advance-2", "RAM", "INCOMPLETE"),  # tests: the same run: the bonus game, balloon ride and ending counted as the world map
	"bb8e87bf/5": ("super-mario-advance-4", "GEO", "INCOMPLETE"),  # tests: a whole TAS played here: World 5's sky and a fortress's far pillars on a layer not taken
	"bb8e87bf/6": ("super-mario-advance-4", "REG", "OVERLOAD"),  # tests: the same run: the credits' sea scene has the world map's layers on: the inventory
	"5ada0f35": ("dragon-ball-z-legacy-of-goku", "OAM", "INCOMPLETE"),  # tests: a whole TAS played here: the counter's icon and the bars in other palettes in some areas
	"5ada0f35/2": ("dragon-ball-z-legacy-of-goku", "TIM", "CONTENT"),  # tests: the same run: the counter taken black while the screen is black between two places
	"5ada0f35/3": ("dragon-ball-z-legacy-of-goku", "REG", "INCOMPLETE"),  # tests: the same run: the pause menu through the credits
	"5ada0f35/4": ("river-city-ransom-ex", "TIM", "RACE"),  # tests: a whole TAS played here: the top bar gone from the game screen, a stale one on the second in shops and the item list
	"45b3ed72": ("dragon-ball-z-legacy-of-goku", "RAM", "OVERLOAD"),  # tests: the USA's TAS played on Europe: the counter's flag stays on through a conversation in flight: its text off the game screen
	"bb8e87bf/7": ("mother-3", "RAM", "INCOMPLETE"),  # tests: a whole TAS played here: a pointer some story battles don't set: told by the battle's BG layers
	"bb8e87bf/8": ("mother-3", "MAC", "CONTENT"),  # tests: the same run: a companion's Status is an empty window
	"b320aed9": ("mother-3", "RAM", "INCOMPLETE"),  # tests: the same run: long story scenes with no scene mark kept the last map or Status: the logo after 20 seconds of talk
	"bb8e87bf/9": ("zelda-the-minish-cap", "RAM", "INCOMPLETE"),  # tests: a whole TAS played here: the last dungeon still loaded through the closing story
	"bb8e87bf/10": ("warioware-inc", "TIM", "RACE"),  # tests: a TAS of every microgame played here: a take asked for as the split ended was waited for ever after: no frame for whole stages
	"bb8e87bf/11": ("warioware-inc", "RAM", "WRONGVAR"),  # tests: the same run: a byte in memory handed out as the game goes: the faces' own sprites instead
	"ac936b15": ("dragon-ball-advanced-adventure", "REG", "OVERLOAD"),  # device (the owner's bug report, Dec 25): a stage being left told by DISPCNT alone, which the story's talks share while a portrait changes: the picture cut up as the HUD
	"4ff90ac2": ("dragon-ball-advanced-adventure", "MAC", "NAV"),  # tests (a whole run played from a TAS, Dec 25): the hidden copy pressed SELECT once, refused in a combo or a hit: the logo through whole boss fights
	"4ff90ac2/2": ("dragon-ball-advanced-adventure", "GEO", "OVERLOAD"),  # tests (a whole run played from a TAS, Dec 25): the boss's bar, moved on the game screen, was in the second screen's picture too
	"4ff90ac2/3": ("dragon-ball-advanced-adventure", "RAM", "STICKY"),  # tests (a whole run played from a TAS, Dec 25): the in-play bits stay set at CONTINUE? after a fall into a pit
	"4ff90ac2/4": ("dragon-ball-advanced-adventure", "TIM", "INCOMPLETE"),  # tests (a whole run played from a TAS, Dec 25): fades made with the whole palette, and black after a skipped scene, not followed
	"b8538b3b": ("godzilla-domination", "REG", "INCOMPLETE"),  # device (the owner, a recorded session): the bars' tiles in another tile block in some stages: no battle seen there
	"b8538b3b/2": ("godzilla-domination", "RAM", "INCOMPLETE"),  # device (the same session): a bonus stage's UFOs in the monsters' table, tagged 2P to 4P
	"1ad305ba": ("ninja-five-o", "REG", "INCOMPLETE"),  # a whole TAS played here: a ninpo's kanji takes the HUD's layer, on another screen block: bars back on the game screen
	"1ad305ba/2": ("ninja-five-o", "OAM", "OVERLOAD"),  # the same run: thrown dynamite at the bars' priority and height, taken for the HUD's
	"1ad305ba/3": ("crash-bandicoot-2-n-tranced", "RAM", "INCOMPLETE"),  # a 101% TAS played here: SAVE GAME still has the level's part loaded
	"1ad305ba/4": ("crash-bandicoot-2-n-tranced", "TIM", "RACE"),  # the same run: no moment with cards and three faces right at once: a card edge-on
	"1ad305ba/5": ("advance-wars-2", "GEO", "RANGE"),  # a whole campaign (.vbm) played here: the minimap of a big map over the intel's text
	"1ad305ba/6": ("warioware-inc", "RAM", "OVERLOAD"),  # a whole TAS played here: the ending's hall has the number of Wario's arrival
	"49991711": ("advance-wars-2", "GEO", "OVERLOAD"),  # the same campaign: low fuel and ammo warnings in the windows' layer, taken for the text box
	"8c4a0fe6": ("dragon-ball-advanced-adventure", "TIM", "INCOMPLETE"),  # device (the owner's bug report, Dec 24): the collectibles screen stood lit through a door's fade to black, and every other fade
	"f22e9d1e": ("densetsu-no-stafy", "RAM", "OVERLOAD"),  # device (the owner's bug report, Dec 24): "in a stage" is a byte that is 00 as soon as a save is loaded: the window before the stage counted as one
	"d05ea78c": ("cruisn-velocity", "TIM", "INCOMPLETE"),  # device (the owner, Dec 24): the logo stood lit through the menus' striped wipe and the black after it
	"76b610e2": ("pokemon-mystery-dungeon-red-rescue-team", "COPY", "STICKY"),  # device (the owner, Dec 24): the last floor's map stood lit through the stairs' fade and the new floor's
	"76b610e2/2": ("v-rally-3", "TIM", "INCOMPLETE"),  # device (the owner, Dec 24): black for 2 1/2 seconds as a stage loads: the logo came back before the HUD
	"76b610e2/3": ("gt-advance-3-pro-concept-racing", "TIM", "INCOMPLETE"),  # device (the owner, Dec 24): the same, for a few frames before the fade in
	"76b610e2/4": ("racing-gears-advance", "TIM", "INCOMPLETE"),  # device (the owner, Dec 24): the logo lit while the game cut to black into a race
	"1249c778": ("super-mario-advance-2", "TIM", "RACE"),  # device (the owner, Dec 24): the game sets its circle a moment late for the first row: a line of the picture flickering at the second screen's top
	"1249c778/2": ("super-mario-advance-2", "REG", "INCOMPLETE"),  # device (the owner's bug report, Dec 24): the keyhole leaves sprites in its shape, so it wasn't taken for a wipe
	"1249c778/3": ("super-mario-advance-2", "RAM", "INCOMPLETE"),  # found replaying that report: 0x1B, the fade out of a level, wasn't a level: the status bar on both screens for 16 frames
	"7d5332f9": ("densetsu-no-stafy-2", "REG", "OVERLOAD"),  # device (the owner's bug reports, Dec 23): the pause's DISPCNT is also a stage's where the far wall shows: the logo while Starfy was high up
	"7d5332f9/2": ("densetsu-no-stafy-3", "TIM", "RACE"),  # device (the owner's bug report, Dec 23): the split came on a frame after the face showed again: the HUD on the game screen for one frame
	"7d5332f9/3": ("mario-pinball-land", "TIM", "RACE"),  # device (the owner's bug reports, Dec 23): the slot's absence waited 30 frames: the cannon's view taken for a room
	"7d5332f9/4": ("super-mario-advance-4", "OAM", "OVERLOAD"),  # device (the owner's bug report, Dec 23): the card boxes are up as a level begins too
	"7d5332f9/5": ("densetsu-no-stafy", "REG", "OVERLOAD"),  # device (the owner's bug report, Dec 23): the pause's registers for a frame as a place loads: the logo between two stars
	"7d5332f9/6": ("super-mario-advance-2", "GEO", "INCOMPLETE"),  # device (the owner's bug report, Dec 23): a mosaic's block that begins in the status bar's rows ends below them: a row of it on the game screen
	"098f8435": ("metroid-zero-mission", "RAM", "INCOMPLETE"),  # tests (a whole game played from a TAS): an item found opens the Status by itself, still saying it is on the map at first
	"4907ba61": ("metroid-fusion", "RAM", "INCOMPLETE"),  # tests (a whole game played from a TAS): the ending's modes not among those off the game: the last map up through it
	"4907ba61/2": ("metroid-zero-mission", "RAM", "INCOMPLETE"),  # tests (looked for after Fusion's): the same
	"521f754a": ("metroid-fusion", "MAC", "NAV"),  # tests (a TAS replayed from power-on): the states a briefing's Status comes from kept where the pause doesn't open: the map on both screens
	"6111db75": ("metroid-zero-mission", "RAM", "INCOMPLETE"),  # tests (scripted play from power-on): no menu probes: the old map up through GAME OVER, the title and the file menu
	"6111db75/2": ("metroid-fusion", "RAM", "INCOMPLETE"),  # tests (the same looked for here; seen in play with a TAS): the same
	"a9dcf0cc": ("mega-man-battle-network-3", "COPY", "STICKY"),  # session (the Azahar job's pictures): a state loaded, the cursor in the same place, kept the last battle's chip
	"fa51831e": ("mega-man-battle-network-3", "TIM", "RACE"),  # session: the net map's screen drawn after a moving panel had carried him off
	"fa51831e/2": ("mega-man-battle-network", "COPY", "CONTENT"),  # device (the owner's Azahar): no room for the map again after a battle's chips
	"13f1ad5c": ("mega-man-battle-network", "COPY", "CONTENT"),  # device (the owner's Azahar): no memory for a third copy beside the map
	"3e7f4df5": ("final-fantasy-tactics-advance", "RAM", "OVERLOAD"),  # player (GitHub issue #169, Japan): FT_MODE 60 is also a battle with a clan met on the world map: the logo all through it
	"f7092af7": ("yu-gi-oh-reshef-of-destruction", "LOGO", "CONTENT"),  # device (the owner, round 2): the picture inside the subtitle's letters, the U's spike cut off
	"32d491b2": ("yu-gi-oh-reshef-of-destruction", "LOGO", "CONTENT"),  # device (the owner, the batch side build): the logo a box of the title picture, the kanji and picture round the lettering
	"95ff6f42": ("yu-gi-oh-the-sacred-cards", "LOGO", "CONTENT"),  # device (the owner, the batch side build): the logo a box of the title picture, the kanji and stone round the lettering
	"a1d5416b": ("yu-gi-oh-the-sacred-cards", "REG", "INCOMPLETE"),  # device (the owner's bug reports): walking about and duels showed the logo, not the Status and the card's Details
	"b74eeb52": ("yu-gi-oh-reshef-of-destruction", "REG", "INCOMPLETE"),  # device (the owner's bug reports, USA and Europe): walking about and duels showed the logo, not the Status and the card's Details
	"8640d750": ("tales-of-phantasia", "REG", "OVERLOAD"),  # device (the owner's reports, round 9): the menu's registers also on its Title page and Japan's name entry: broken pictures taken
	"242f9d60": ("pac-man-collection", "LOGO", "RACE"),  # device (the owner's notes, Dec 21, the batch's side build 6): the other three games' logos were only made once each was started: the logo missing at first
	"242f9d60/2": ("pac-man-collection", "LOGO", "CONTENT"),  # device (the owner's notes, Dec 21): the title banner's red at the logo's edges, among the counters
	"3707cf03": ("pac-man-collection", "COPY", "INCOMPLETE"),  # device (the owner's report, Dec 22, side build 10): Arrangement's round 2 maze not over both screens, only round 1 was looked at
	"39c5231d": ("pac-man-collection", "COPY", "WRONGVAR"),  # device (the owner's notes, Dec 23, side build 14): Pac-Mania's ghosts flickered on the second screen: the game places its characters from Pac-Man's own position, not the copy's camera, so they were drawn only where the game's view had them
	"fff68f52": ("pac-man-collection", "GEO", "INCOMPLETE"),  # device (the owner's notes, Dec 24, side build 18): Pac-Mania's score on neither screen; not reproduced on the host; a fallback (the split given up when it catches nothing for 2 s) and logging
	"97dea2c0": ("pac-man-collection", "COPY", "REGION"),  # device (the owner's report, Dec 24, side build 19, every release): Japan's Pac-Mania keeps its camera code and RAM elsewhere: no view
	"8640d750/2": ("tales-of-phantasia", "RAM", "REGION"),  # device (the owner's reports, round 9): the little map's flag elsewhere in Europe and Japan: no map
	"b335a76b": ("tales-of-phantasia", "REG", "OVERLOAD"),  # device (the owner's report, the batch side build, slot 2): the menu's registers stay while it closes into black: a black picture taken
	"b335a76b/2": ("tales-of-phantasia", "RAM", "OVERLOAD"),  # device (the owner's bug report): the walking flag stays 1 in battles: SELECT pressed there, failing, once a second
	"bdf6353a": ("super-monkey-ball-jr", "RAM", "RACE"),  # device (the owner's bug reports, round 7, Europe and USA): the mode read 0 at one menu check mid-floor (after rewinding): the preview dropped, the HUD on black
	"bdf6353a/2": ("super-monkey-ball-jr", "RAM", "INCOMPLETE"),  # device (the owner's bug report, round 7): Beginner's Congratulations is mode 9, as a goal: the preview kept
	"431b71a5": ("super-monkey-ball-jr", "PIX", "CONTENT"),  # device (the owner's bug report, round 6): Floor 6's rocks black at the edges read as the wipe: the preview taken again every second
	"97da3de7": ("yoshi-topsy-turvy", "GEO", "OVERLOAD"),  # device (the owner's notes, Dec 22, side build 8): BG3 holds the game's "Give It a Try" boxes as well as the bar: they came through on the second screen
	"a4d1caf6": ("yoshi-topsy-turvy", "OAM", "EXACT"),  # device (the owner's report, Dec 22, side build 11): an apple stayed on the game screen: their tiles change from level to level
	"072f2bcd": ("yoshi-topsy-turvy", "GEO", "OVERLOAD"),  # device (the owner's notes, Dec 23, side build 14): the rows under the bar painted even where the level has its own rows (a jump raises the camera)
	"072f2bcd/2": ("yoshi-topsy-turvy", "RAM", "WRONGVAR"),  # found fixing it: 0x03001E5C, taken for the camera, is the sky's scroll
	"3f56b37e": ("yoshi-topsy-turvy", "TIM", "RACE"),  # device (the owner's notes, Dec 23, side build 15): the level test fails for a frame between screens: a one-frame logo flash
	"3f56b37e/2": ("yoshi-topsy-turvy", "PIX", "CONTENT"),  # device (the owner's notes, Dec 23): the fill's tile chosen again as the screen changed: flashing
	"26bc6cfd": ("yoshi-topsy-turvy", "OAM", "INCOMPLETE"),  # tests: Yoshi as a ball, a balloon, on a pole or off the screen: the logo, the apples left on the game screen
	"42d40187": ("yoshi-topsy-turvy", "OAM", "INCOMPLETE"),  # device (the owner's report, Dec 31, v2.0): only the apples' sprite sizes taken off: gold, dumbbells, roses and bats left on the game screen
	"42d40187/2": ("yoshi-topsy-turvy", "OAM", "INCOMPLETE"),  # tests: a level told by the apples: the logo where Yoshi is a ball in other courses
	"92201d2c": ("yoshi-topsy-turvy", "OAM", "CONTENT"),  # device (the owner's bug reports, Dec 23, side build 16): stage 2's apples are palette 4, not 3: the HUD partly on the game screen again
	"92201d2c/2": ("yoshi-topsy-turvy", "GEO", "OVERLOAD"),  # device (the owner's bug report): the page turn is drawn into the level's layers, no window: the fill went over its bottom
	"92201d2c/3": ("yoshi-topsy-turvy", "TIM", "RACE"),  # device (the owner's bug report): the bar mostly cleared in the page turn: it flickered on the second screen
	"92201d2c/4": ("yoshi-topsy-turvy", "TIM", "STICKY"),  # device (the owner's bug report): a new stage kept the last stage's sky and Yoshi
	"11f4e2da": ("yoshi-topsy-turvy", "TIM", "OVERLOAD"),  # device (the owner's bug report, Dec 23, side build 17): the hold over a failed level test also held over the screen after a level: stray rows along its bottom
	"11f4e2da/2": ("yoshi-topsy-turvy", "PIX", "CONTENT"),  # device (the owner's bug report): the game fades by its palette: the fill kept its full colour
	"d03fd0db": ("yoshi-topsy-turvy", "PIX", "CONTENT"),  # device (the owner's notes, Dec 24, side build 18): the second screen's still didn't fade with the game's palette
	"d03fd0db/2": ("yoshi-topsy-turvy", "TIM", "RACE"),  # device (the owner's notes, Dec 24): the still taken while the level faded in: Yoshi a black shape
	"d03fd0db/3": ("yoshi-topsy-turvy", "REG", "INCOMPLETE"),  # device (the owner's notes, Dec 24): the level test needed Yoshi's sprite, up a frame after the level: the bar on the game screen for its first frames
	"6df537db": ("yoshi-topsy-turvy", "GEO", "OVERLOAD"),  # device (the owner's bug report, Dec 24, side build 19): 1-3's snowball grows past the level's floor, into the rows taken for stale tiles: painted over
	"a5843f8a": ("super-monkey-ball-jr", "OAM", "EXACT"),  # device (the owner's bug report, round 4): the SCORE label's tile is 617 on a Bonus floor, not 648: no HUD split, no preview
	"485846a5": ("super-monkey-ball-jr", "RAM", "INCOMPLETE"),  # device (the owner, round 3): 0x02011FCD is 2 in Floor 3's preview, not 4: no preview taken from Floor 3 on
	"236dbb6d": ("super-monkey-ball-jr", "TIM", "RACE"),  # device (the owner's bug report, round 2): Floor 3 kept Floor 2's preview: the take only in the 33-frame wipe
	"b61b9f6e": ("top-gear-rally", "REG", "EXACT"),  # issue #173 (a player): Paradise City's and Great Heights' BG3CNT is 0xDC82, not 0xFC82: the logo through the race
	"b61b9f6e/2": ("top-gear-rally", "OAM", "INCOMPLETE"),  # issue #173 (a player): 2nd's "nd" is 32x16, the other endings 16x16: it stayed on the game screen
	"b61b9f6e/3": ("top-gear-rally", "GEO", "INCOMPLETE"),  # tests (issue #173's work): Great Heights' sky is the backdrop colour: black behind the HUD
	"c173433a/3": ("top-gear-rally", "TIM", "RACE"),  # device (the owner's bug report): Arcade fades in with the HUD up: the scenery taken black
	"c173433a/2": ("top-gear-rally", "OAM", "INCOMPLETE"),  # device (the owner's bug report): Arcade's "timer" label (32x16) and checkpoint flag with 0/8 stayed on the game screen
	"c173433a": ("top-gear-rally", "LOGO", "CONTENT"),  # device (the racing batch's side build): the logo's clear pixels magenta, a purple fringe when smoothly scaled
	"8af78259": ("tom-and-jerry-in-infurnal-escape", "LOGO", "CONTENT"),  # device (the owner's notes, Dec 21, side build 6): the logo without Tom and Jerry, the title's rings in it
	"c5975d0b": ("tom-and-jerry-in-infurnal-escape", "COPY", "STICKY"),  # tests (the all-levels states, Dec 23): the copy kept from level to level had its setter already blanked, and the check refused it: every level after the first on the logo
	"c5975d0b/2": ("tom-and-jerry-in-infurnal-escape", "REG", "OVERLOAD"),  # tests (Dec 23): the pause menu's level select has every layer on: a map made from it
	"e15a232f": ("tom-and-jerry-in-infurnal-escape", "COPY", "CONTENT"),  # device (the owner's notes, Dec 23, side build 15): the Final Confrontation falls the moment it loads: its map broken
	"e15a232f/2": ("tom-and-jerry-in-infurnal-escape", "COPY", "CONTENT"),  # device (the owner's notes): Kitties in the Castle level 4's map broken at its far right: the level's data runs on past its walls
	"e15a232f/3": ("tom-and-jerry-in-infurnal-escape", "TIM", "RACE"),  # device (the owner's bug report): Tom's head taken as the next level faded in from black: a black shape
	"441b777a": ("tom-and-jerry-in-infurnal-escape", "OAM", "RACE"),  # device (the owner's bug report, Dec 23, side build 16): the lives head blinks on a health pickup: the HUD back on the game screen
	"441b777a/2": ("tom-and-jerry-in-infurnal-escape", "COPY", "CONTENT"),  # device (the owner's bug report): the first level's map broken at its far right
	"7e425a3d": ("tom-and-jerry-in-infurnal-escape", "OAM", "RANGE"),  # device (the owner's bug report, Dec 23, side build 17): the invisibility glasses' burst in the bottom-right corner, outside the HUD's boxes
	"23c1cda4": ("tom-and-jerry-in-infurnal-escape", "COPY", "WRONGVAR"),  # device (the owner's screenshot, Dec 24, side build 18): props twice on the map (the first hut's roof): the game streams tiles for its layers' own positions, which went toward Tom while the copy's camera was held elsewhere
	"db189f2c": ("moto-racer-advance", "GEO", "CONTENT"),  # device (the racing batch's side build): the game's own garbage first row in a race, plainer with the split's redraw
	"68d4bb61": ("sega-rally-championship", "GEO", "CONTENT"),  # device (the racing batch's side build): the snow is on the HUD's layer; flakes in the HUD's corners went to the second screen
	"991d0bfb": ("toca-world-touring-cars", "GEO", "OVERLOAD"),  # device (the racing batch's side build): the rev needle is drawn into the kerbs' layer, so the split by layer left it on the game screen
	"3200f7ce": ("toca-world-touring-cars", "OAM", "OVERLOAD"),  # device (the owner's bug report, the racing batch's side build): the course's floodlights share the HUD's palettes and passed through its corner boxes
	"e4556ad4": ("lord-of-the-rings-the-two-towers", "REG", "INCOMPLETE"),  # device (the owner's bug report): a shrine's shop opening (faded black, its own layers before the menu word) read as off-game: the logo for good; the shop taken for the Backpack
	"79b3d920": ("lord-of-the-rings-the-two-towers", "RAM", "WRONGVAR"),  # device (the owner's bug report): the scene word read 0 in Caradhras' second stretch, in play, as on the title: the logo, no captures
	"5692a079": ("kirby-tilt-n-tumble", "LOGO", "CONTENT"),  # device (the owner's notes, Dec 21, side build 6): the cloud's light blue cut out of the logo with the sky
	"5a05278a": ("kirby-tilt-n-tumble", "TIM", "OVERLOAD"),  # device (the owner's notes, Dec 21, side build 7): the game jumps on a fast fall of the forward reading: lifting a finger after a drag upwards made Kirby jump
	"69155b6c": ("kirby-tilt-n-tumble", "TIM", "CONTENT"),  # device (the owner's notes, Dec 22, side build 8): Kirby rolled with nothing touched: the device's stick doesn't rest at its centre; not reproduced on the host
	"4fbaeaa3": ("kurukuru-kururin", "RAM", "INCOMPLETE"),  # tests (v1.9.1's final dev build): Play Again's frames with the course let go turned the HUD off with its sprites still drawn: on the game screen
	"56396bcc": ("the-pinball-of-the-dead", "COPY", "RACE"),  # tests (flaky on GitHub): both copies' tile queues in one buffer, from two threads (Sonic Pinball Party and Muppet Pinball Mayhem too)
	"d7a10be2": ("slime-morimori-dragon-quest", "RAM", "WRONGVAR"),  # device: 0x0200460F was a task slot's byte, not the pause flag: other rooms read 8, no pages
	"d7a10be2/2": ("slime-morimori-dragon-quest", "RAM", "INCOMPLETE"),  # device: a door's sub-scenes (0x05, 0x00, 0x01) brought the logo and dropped the pages
	"d7a10be2/3": ("slime-morimori-dragon-quest", "TIM", "RACE"),  # device: paused pages slow to follow (a capture each time)
	"11a7c243": ("street-fighter-alpha-3", "OAM", "OVERLOAD"),  # device (the owner's bug report, Europe): fighters' shadows, dust and pieces with tiles under 96 went to the second screen with the HUD
	"ccc0336b": ("mario-power-tennis", "PIX", "OVERLOAD"),  # device: Change Court taken for a score in the band
	"7626b01c": ("mario-power-tennis", "REG", "INCOMPLETE"),  # device: the pause menu kept the live view (black)
	"7626b01c/2": ("mario-power-tennis", "COPY", "RACE"),  # device: a long frame, copies off their rows (flicker)
	"7626b01c/3": ("mario-power-tennis", "COPY", "RANGE"),  # device: the ball wrapped into the top copy's rows
	"c3282202": ("mario-power-tennis", "COPY", "STICKY"),  # headless (code cleanup round 27): the band kept the score from before a state load
	"9167efed": ("mario-golf-advance", "OAM", "RACE"),  # device: the strokes, which the game blinks, blinked on the second screen
	"00242f6a": ("mario-golf-advance", "OAM", "OVERLOAD"),  # device: Select course's emblem taken for PAR / PIN
	"51ad2202": ("mario-golf-advance", "REG", "INCOMPLETE"),  # device: the player's own layout view (window 0 on) not taken for the course: the HUD stayed on the game screen
	"c73a70e8": ("mario-golf-advance", "OAM", "OVERLOAD"),  # device: Camera View's B Button prompt (32x8, priority 0) taken with the wind's arrow: half on each screen
	"062ee98f": ("mario-golf-advance", "OAM", "INCOMPLETE"),  # device: B's shot count (16x8, priority 1) left on the game screen
	"062ee98f/2": ("mario-golf-advance", "OAM", "RANGE"),  # device: Impact Marker Mode's bigger ball left of the bottom-right box
	"062ee98f/3": ("mario-golf-advance", "TIM", "RACE"),  # device: the HUD faded with the game's turn to behind the golfer
	"fcbebb52": ("mario-golf-advance", "RAM", "INCOMPLETE"),  # owner's putting state: putts aim with the phase at 0, so no layout for them
	"645af1b7": ("metroid-fusion", "RAM", "REGION"),
	"851bfb44": ("metroid-fusion", "TIM", "RACE"),  # device: the TARGET plate, drawn every other frame, missed on the other beat
	"adc830a9": ("mega-man-battle-network-4", "COPY", "STICKY"),
	"3368f45c": ("mother-1-2", "MAC", "RACE"),
	"18868e74": ("shin-megami-tensei-2", "OAM", "CONTENT"),
	"455c4a9b": ("pokemon-mystery-dungeon-red-rescue-team", "GEO", "OVERLOAD"),
	"11468587": ("pokemon", "MAC", "NAV"),
	"be8e6d21": ("duel-masters-kaijudo-showdown", "LOGO", "CONTENT"),
	"51361374": ("duel-masters-sempai-legends", "RAM", "INCOMPLETE"),  # device: duels showed the logo (the screen byte's values in a duel weren't covered)
	"51361374/2": ("duel-masters-sempai-legends", "RAM", "OVERLOAD"),  # device: the coin flip before a duel read as the card list (screen 1, mode 5)
	"f972d29c": ("duel-masters-sempai-legends", "RAM", "INCOMPLETE"),  # device: the opponent's turn kept the last card; the owner wants the logo (the turn wasn't read)
	"60948930": ("duel-masters-kaijudo-showdown", "LOGO", "CONTENT"),
	"c558162c": ("duel-masters-shadow-of-the-code", "RAM", "INCOMPLETE"),  # the opponent's turn wasn't read (device, Dec 8, 2026)
	"c558162c/2": ("duel-masters-shadow-of-the-code", "REG", "OVERLOAD"),  # the scene after a prize pack has the list's BG bases (device)
	"68476e1d": ("duel-masters-shadow-of-the-code", "RAM", "WRONGVAR"),  # 0x0200FAF4 was the music, not the mode: the last shield changes it (device, Dec 9, 2026)
	"313d9693": ("duel-masters-shadow-of-the-code", "PIX", "OVERLOAD"),  # the name bar's rows hashed in the battle zone, where sprites move (device, Dec 10, 2026)
	"b0d0a2d8": ("yu-gi-oh-7-trials-to-glory", "RAM", "INCOMPLETE"),
	"69176fde": ("yu-gi-oh-7-trials-to-glory", "RAM", "INCOMPLETE"),
	"07708cb7": ("pokemon", "MAC", "CONTENT"),
	"3c31d4ce": ("zelda-the-minish-cap", "OAM", "CONTENT"),
	"2ad0f12c": ("konami-krazy-racers", "TIM", "RACE"),  # owner's report "Woah", Dec 9: the HUD waited for the fly-over camera's swing counter (0x0201BF26 = 0) and sat on the game screen for the fly-over's ~190 frames
	"2ad0f12c/2": ("konami-krazy-racers", "OAM", "INCOMPLETE"),  # owner's report "Item", Dec 9: the item in the holder stayed a game-screen sprite, and the holder's black BG0 put back over it covered it
	"2ad0f12c/3": ("konami-krazy-racers", "OAM", "RANGE"),  # owner's report "Square", Dec 9: the frame round your face was only taken on the list's first row (y 20-44)
	"38ef1475": ("zelda-the-minish-cap", "OAM", "RANGE"),
	"8c6ff745": ("pokemon", "MAC", "NAV"),
	"885b99de": ("pokemon", "MAC", "NAV"),
	"32f9081f": ("final-fantasy-iv-advance", "MAC", "NAV"),
	"a95df1e7": ("final-fantasy-vi-advance", "RAM", "STICKY"),
	"afdaa7e6": ("final-fantasy-iv-advance", "MAC", "NAV"),
	"8b811eff": ("shin-megami-tensei", "TIM", "RACE"),
	"b49ab61f": ("final-fantasy-iv-advance", "MAC", "NAV"),
	"c0332dfb": ("shin-megami-tensei", "GEO", "RANGE"),
	"bcf280e1": ("final-fantasy-v-advance", "RAM", "WRONGVAR"),
	"535e0379": ("final-fantasy-1-2-dawn-of-souls", "GEO", "REGION"),
	"8e8c8166": ("final-fantasy-1-2-dawn-of-souls", "OAM", "WRONGVAR"),
	"22bacc65": ("banjo-kazooie-gruntys-revenge", "RAM", "WRONGVAR"),
	"1783327d": ("pokemon-pinball", "LOGO", "REGION"),
	"2a0dc15f": ("lady-sia", "OAM", "OVERLOAD"),
	"a2bb4e1c": ("mario-and-luigi-superstar-saga", "RAM", "OVERLOAD"),
	"01b51355": ("mega-man-battle-network-2", "TIM", "CONTENT"),
	"8a20bc1e": ("baldurs-gate-dark-alliance", "GEO", "CONTENT"),
	"61630a0c": ("godzilla-domination", "COPY", "INCOMPLETE"),
	"a3b55b30": ("final-fantasy-1-2-dawn-of-souls", "MAC", "RACE"),
	"0cb0f5dc": ("mario-vs-donkey-kong", "OAM", "RACE"),
	"82c49b0d": ("mega-man-battle-network-2", "PIX", "CONTENT"),
	"681432f0": ("mother-3", "RAM", "OVERLOAD"),
	"bd35cf31": ("mother-3", "RAM", "INCOMPLETE"),
	"cab2f51e": ("spider-man-mysterios-menace", "REG", "EXACT"),
	"1182bce3": ("f-zero-maximum-velocity", "OAM", "RANGE"),
	"1ceb151e": ("mario-and-luigi-superstar-saga", "OAM", "RANGE"),
	"a9f18517": ("mario-and-luigi-superstar-saga", "RAM", "REGION"),
	"f4f8687f": ("mega-man-battle-network", "RAM", "INCOMPLETE"),
	"e0a1bd9b": ("banjo-pilot", "OAM", "OVERLOAD"),  # the owner's bug reports "Boom" and "Item", Dec 8: the heads' 8x8 rule also took a crash's stars and dust and the item boxes' sparks
	"e0a1bd9b/2": ("banjo-pilot", "OAM", "RANGE"),  # the owner's bug report "Mini", Dec 9: the heads' tile range (44-143) one effect too tight, a music note moved the HUD's tiles up by 64
	"e0a1bd9b/3": ("banjo-pilot", "GEO", "INCOMPLETE"),  # tester, Dec 9: the backdrop's fixed rows with the horizon moved by the plane's pitch (a race loaded while climbing): sand in the band
	"e0a1bd9b/4": ("banjo-pilot", "OAM", "OVERLOAD"),  # Dec 9: an item's blast at the screen's left edge taken for the Jiggy puzzle
	"e0a1bd9b/5": ("banjo-pilot", "TIM", "RACE"),  # review, Dec 9: the last race's scenery shown for the first frames of the next race, till the new grab
	"e0a1bd9b/6": ("banjo-pilot", "TIM", "RACE"),  # the owner's reports (GT, CNS, KKR), Dec 9: the HUD bright over black at each start with the scenery fading in after it
	"e0a1bd9b/7": ("banjo-pilot", "COPY", "STICKY"),  # review, Dec 9: a state of another course loaded mid-race kept the old course's scenery (taken-once flag stayed set)
	"ffa90a7c": ("mega-man-battle-network", "COPY", "CONTENT"),
	"e373e703": ("mega-man-battle-network", "TIM", "RACE"),
	"b536c78d": ("eragon", "GEO", "RANGE"),
	"8fd4ffd9": ("gt-advance-3-pro-concept-racing", "OAM", "RANGE"),
	"7542cec1": ("mega-man-battle-network", "COPY", "REGION"),
	"bc53cdcc": ("muppet-pinball-mayhem", "COPY", "RACE"),
	"a4ada125": ("ninja-five-o", "TIM", "RACE"),
	"da0086fe": ("ninja-five-o", "GEO", "OVERLOAD"),
	"33a48e63": ("muppet-pinball-mayhem", "COPY", "WRONGVAR"),
	"94b46b2d": ("ninja-five-o", "LOGO", "CONTENT"),
	"4b4f5463": ("mega-man-battle-network", "RAM", "INCOMPLETE"),
	"277a40e8": ("mega-man-battle-network", "GEO", "CONTENT"),
	"d88f5eb2": ("mega-man-battle-network", "GEO", "INCOMPLETE"),  # device: the description's text area too narrow
	"d88f5eb2/2": ("mega-man-battle-network-4", "PIX", "CONTENT"),  # device (two bug reports): Blue Moon's blue line taken for the ink
	"62f8cc64": ("tactics-ogre", "PIX", "OVERLOAD"),
	"62f8cc64/2": ("tactics-ogre", "TIM", "RACE"),
	"a92989aa": ("tactics-ogre", "RAM", "REGION"),
	"73ef10be": ("tactics-ogre", "RAM", "INCOMPLETE"),
	"b68f4729": ("tactics-ogre", "PIX", "CONTENT"),
	"55ced0c9": ("tactics-ogre", "RAM", "INCOMPLETE"),
	"69bc0fb6": ("yu-gi-oh-the-eternal-duelist-soul", "RAM", "WRONGVAR"),
	"345370b4": ("yu-gi-oh-the-eternal-duelist-soul", "RAM", "OVERLOAD"),
	"0201f8a4": ("yu-gi-oh-the-eternal-duelist-soul", "RAM", "OVERLOAD"),
	"d1fd7856": ("final-fantasy-tactics-advance", "TIM", "RACE"),
	"36d40dbf": ("super-mario-advance-4", "RAM", "INCOMPLETE"),
	"2477f5e6": ("super-mario-advance-4", "REG", "CONTENT"),
	"2cec2121": ("super-mario-advance-4", "REG", "OVERLOAD"),
	"3d17695c": ("f-zero-maximum-velocity", "RAM", "OVERLOAD"),
	"1ebab725": ("sonic-advance-3", "TIM", "RACE"),
	"c5b29a74": ("wario-land-4", "OAM", "RACE"),
	"32253437": ("mario-and-luigi-superstar-saga", "RAM", "WRONGVAR"),
	"252d5ee9": ("cartoon-network-speedway", "GEO", "RANGE"),  # owner's report "Smoke", Dec 8: an attack's smoke is BG0 from row 40, above the copy-back box (pause menu: row 56)
	"252d5ee9/2": ("cartoon-network-speedway", "TIM", "RACE"),  # owner's report "Hud", Dec 8: the HUD waited for the fade-in's end (BLDY 0) and sat on the game screen for the fade's 16 frames
	"252d5ee9/3": ("cartoon-network-speedway", "GEO", "RANGE"),  # owner's screenshots, Dec 9: a picture box the game hangs below the portrait (rows 64-87) was cut across the screens by the portrait's box ending at row 73
	"252d5ee9/4": ("cartoon-network-speedway", "GEO", "INCOMPLETE"),  # owner's report "Sidekick unlock", Dec 9: the sidekick box, a state the tests never had, was still cut across the screens; its own move, only while its tiles are in the map
	"252d5ee9/5": ("cartoon-network-speedway", "GEO", "INCOMPLETE"),  # owner's choice after her "Sidekick unlock" report, Dec 9: the portrait and its sidekick box a fixed 72 rows down (vhow 'F'), as the game draws them, instead of a box of their own that left a hole
	"252d5ee9/6": ("cartoon-network-speedway", "TIM", "RACE"),  # owner's report "Cn", Dec 9: the HUD showed on black before the scenery was taken (frames 243-276 of the replay); now black till the take, then fading in with it
	"cdb32daa": ("mario-and-luigi-superstar-saga", "RAM", "WRONGVAR"),
	"625a5ffe": ("mario-and-luigi-superstar-saga", "RAM", "WRONGVAR"),
	"05401f27": ("super-mario-advance-4", "RAM", "OVERLOAD"),
	"bb1a5690": ("lady-sia", "OAM", "RANGE"),
	"9d714084": ("harvest-moon-friends-of-mineral-town", "TIM", "RACE"),
	"97d01b7b": ("sonic-advance-2", "OAM", "CONTENT"),
	"9b63d83e": ("f-zero-maximum-velocity", "RAM", "INCOMPLETE"),
	"ec620602": ("f-zero-maximum-velocity", "RAM", "INCOMPLETE"),
	"bdb2ff7a": ("sonic-advance-3", "OAM", "OVERLOAD"),
	"a06ca3e8": ("super-mario-advance-4", "RAM", "INCOMPLETE"),
	"a06ca3e8/2": ("super-mario-advance-4", "RAM", "WRONGVAR"),
	"6795e48a": ("super-mario-advance-4", "MAC", "NAV"),
	"a4a48b03": ("super-mario-advance-4", "LOGO", "CONTENT"),
	"56d2b1ce": ("super-mario-advance-4", "PIX", "CONTENT"),
	"f11ba56c": ("zoids-legacy", "RAM", "STICKY"),
	"374d579b": ("golden-sun-2", "LOGO", "CONTENT"),
	"8b177c5c": ("lady-sia", "RAM", "WRONGVAR"),
	"527167fe": ("zoids-legacy", "RAM", "INCOMPLETE"),
	"aadd514d": ("golden-sun-2", "GEO", "CONTENT"),
	"cc56d74e": ("final-fantasy-tactics-advance", "RAM", "OVERLOAD"),
	"d8b0881a": ("final-fantasy-tactics-advance", "RAM", "STICKY"),
	"5b806da7": ("final-fantasy-tactics-advance", "RAM", "INCOMPLETE"),
	"caae94ae": ("final-fantasy-tactics-advance", "RAM", "RACE"),
	"4e87d3b1": ("final-fantasy-tactics-advance", "GEO", "CONTENT"),
	"7aa846ab": ("sonic-advance", "TIM", "CONTENT"),
	"bc2beb51": ("advance-wars", "RAM", "REGION"),
	"543a4f0c": ("lady-sia", "OAM", "CONTENT"),
	"59dbc9d8": ("kingdom-hearts-chain-of-memories", "PIX", "CONTENT"),
	"b378b3bc": ("sonic-advance-2", "REG", "EXACT"),
	"25d205a3": ("digimon-racing", "TIM", "INCOMPLETE"),  # a rewind forgot that the race's backdrop was taken (backGrabbed), so a pause and resume after it took it again
	"a3ebd423": ("lady-sia", "PIX", "OVERLOAD"),
	"9f34b7be": ("kingdom-hearts-chain-of-memories", "OAM", "CONTENT"),
	"3e688972": ("f-zero-gp-legend", "OAM", "OVERLOAD"),
	"f43953bf": ("dragon-ball-z-legacy-of-goku", "TIM", "RACE"),
	"a1c05937": ("f-zero-gp-legend", "OAM", "RANGE"),
	"7c1f7579": ("dragon-ball-z-legacy-of-goku", "GEO", "CONTENT"),
	"eb84b6ff": ("sonic-pinball-party", "COPY", "RACE"),
	"c86c0871": ("sonic-pinball-party", "LOGO", "RANGE"),
	"167e3682": ("spider-man-mysterios-menace", "RAM", "STICKY"),
	"167e3682/2": ("spider-man-mysterios-menace", "REG", "OVERLOAD"),
	"fd3cb867": ("tactics-ogre", "RAM", "REGION"),
	"ba1d76fd": ("final-fantasy-tactics-advance", "GEO", "REGION"),
	"9646aa3f": ("advance-wars", "RAM", "INCOMPLETE"),
	"9646aa3f/2": ("final-fantasy-tactics-advance", "RAM", "REGION"),
	"fca543e0": ("golden-sun", "RAM", "REGION"),
	"fca543e0/2": ("golden-sun", "RAM", "OVERLOAD"),
	"fca543e0/3": ("super-mario-advance-2", "RAM", "REGION"),
	"a5887836": ("final-fantasy-tactics-advance", "MAC", "NAV"),
	"d385d56c": ("golden-sun", "RAM", "INCOMPLETE"),
	"ef178e2c": ("golden-sun", "RAM", "WRONGVAR"),
	"bc0c3d4c": ("super-mario-advance-2", "GEO", "OVERLOAD"),
	"c2e66fd2": ("final-fantasy-tactics-advance", "RAM", "INCOMPLETE"),
	"3fa3fbe9": ("final-fantasy-tactics-advance", "RAM", "STICKY"),
	"12f6e545": ("pokemon-pinball", "COPY", "CONTENT"),
	"dc94ccb3": ("advance-wars-2", "LOGO", "CONTENT"),
	"ee0faca7": ("advance-wars-2", "GEO", "CONTENT"),
	"ab4419cb": ("advance-wars", "REG", "INCOMPLETE"),
	"e7c6cb90": ("fire-emblem", "RAM", "INCOMPLETE"),
	"c9048a96": ("fire-emblem", "OAM", "CONTENT"),
	"9c9704db": ("nicktoons-racing", "TIM", "RACE"),  # owner's report, Dec 9: "the one frame flash": the HUD was on the game screen for the countdown's first frame (the game draws it after the frame's first line); the split now starts a frame early, from the fly-over's own timer
	"9c9704db/2": ("nicktoons-racing", "RAM", "STICKY"),  # owner's choice, Dec 9: a Cup's next course showed the last course's scenery behind the HUD for two frames; the race flag stays set into it, so the scenery is dropped as the HUD comes on (hud.backdropFresh)
	"9c9704db/3": ("nicktoons-racing", "RAM", "REGION"),  # owner's request, Dec 9: Europe's RACE RESULTS stayed on the game screen, the race state byte (0x03004874 in the USA) being at 0x03004888 there; no case ran a finish in Europe
	"9c9704db/4": ("nicktoons-racing", "GEO", "RANGE"),  # review, Dec 9: the French "APPUIE SUR START !" (x 48-192) is wider than English's PRESS START! (64-175): half on each screen; the title's demo race was taken for a race (RAM 0x03004820, its flag); the corner pieces' half-built first frame
	"9c9704db/5": ("nicktoons-racing", "RAM", "INCOMPLETE"),  # owner's bug report, Dec 9: a state saved on the pause menu came back with the logo: the HUD is held through a pause only while it's on, and the game keeps none in memory while paused (BG1 is the menu, no HUD sprite)
	"9c9704db/6": ("nicktoons-racing", "TIM", "INCOMPLETE"),  # owner's bug report, Dec 9 ("rewinding recaptures the background"): a rewind was treated like a state load and took the scenery again from the rewound moment; also the other racing games with backdropWhen (CNS, Banjo-Pilot, KKR, GT1, GT2) and Digimon's pause after a rewind
	"1e12120e": ("fire-emblem", "OAM", "INCOMPLETE"),
	"9008cf9d": ("fire-emblem", "RAM", "WRONGVAR"),
	"ab5acfe5": ("advance-wars", "OAM", "OVERLOAD"),
	"f7e8b9eb": ("advance-wars", "OAM", "RANGE"),
	"f7e8b9eb/2": ("advance-wars", "TIM", "CONTENT"),
	"e1d05877": ("advance-wars", "GEO", "RANGE"),
	"5753802a": ("advance-wars", "TIM", "STICKY"),
	"a9dd5914": ("advance-wars", "OAM", "CONTENT"),
	"3cf64323": ("super-mario-advance-2", "REG", "INCOMPLETE"),
	"0645ffc0": ("super-mario-advance-2", "REG", "EXACT"),
	"173c536d": ("tony-hawks-pro-skater-3", "OAM", "RANGE"),
	"80128bfd": ("super-mario-advance-2", "TIM", "RACE"),
	"83406d54": ("final-fantasy-tactics-advance", "OAM", "CONTENT"),
	"95adcdb3": ("final-fantasy-tactics-advance", "REG", "EXACT"),
	"477c4c63": ("super-mario-advance-2", "REG", "OVERLOAD"),
	"c80db06a": ("tony-hawks-pro-skater-2", "RAM", "WRONGVAR"),
	"a32158a1": ("metroid-zero-mission", "TIM", "RACE"),
	"9c37125d": ("zelda-a-link-to-the-past", "PIX", "OVERLOAD"),
	"6d5a98a7": ("zelda-a-link-to-the-past", "TIM", "RACE"),
	"0d770d01": ("sonic-pinball-party", "COPY", "RACE"),  # issue #127 (device): copies run from the state kept from before a load
	"0d770d01/2": ("sonic-pinball-party", "OAM", "INCOMPLETE"),  # issue #127: no sprites placed in the intro / sweep
	"5b9e16b0": ("sonic-pinball-party", "COPY", "OVERLOAD"),  # issue #127 (device): a copy's own sideways pan carried
	"b1c46146": ("sonic-pinball-party", "COPY", "RACE"),  # issue #127 (device): a copy taken mid-frame placed the game's sprites
	"a37795d6": ("sonic-pinball-party", "COPY", "RACE"),  # issue #127 (device): long frames after SHOOT BONUS, the copy's scroll and sprites the game's
	"608d9f35": ("warioware-inc", "REG", "INCOMPLETE"),  # tester's report, Dec 9: a beaten 9-Volt boss draws on BG2, never BG1, so onCold's BG1 probe missed it: the Game Boy's closing zoom and red static showed on the game screen for ~32 frames
	"f236591d": ("warioware-inc", "REG", "INCOMPLETE"),  # found beside it, Dec 10: Dr. Crygor's boss frame is BG1CNT 0x1D03, not the 0x1D09 of every other microgame, so his clear's toilet zoom showed for ~15 frames when the boss ran long or was loaded into
	"6f84e216": ("007-everything-or-nothing", "RAM", "WRONGVAR"),  # device, Dec 3: the "mission loaded" bit was a level-1 object in EWRAM (other values in the Cairo Casino)
	"6f84e216/2": ("007-everything-or-nothing", "RAM", "OVERLOAD"),  # device, Dec 3: screen 0x11 is also Mission Complete! and the Briefing, not only the pause menu's Objectives
	"6f84e216/3": ("007-everything-or-nothing", "MAC", "RACE"),  # device, Dec 3: the hidden copy's START let pass by the game for a moment after a prompt
	"91f3b37b": ("007-everything-or-nothing", "OAM", "OVERLOAD"),  # device, Dec 3: the rope Bond rappels on is priority 0 like the HUD; its top went with the split
	"1509c959": ("max-payne", "LOGO", "CONTENT"),  # device: the logo's clear pixels kept the title's magenta backdrop, a purple rim when smoothly scaled
	"1509c959/2": ("max-payne", "OAM", "INCOMPLETE"),  # device: the pause box (the game hides its HUD) turned the HUD off: the logo
	"1509c959/3": ("max-payne", "TIM", "RACE"),  # device: one frame of HUD on the game screen as the pause ended (the split off till onWith)
	"1509c959/4": ("max-payne", "PIX", "INCOMPLETE"),  # device: a doorway's palette fade dimmed the HUD on the second screen
	"6ceef940": ("max-payne", "OAM", "OVERLOAD"),  # device: the floor's guns and a body (priority 0 in the HUD's rows) went to the second screen
	"b02b1377": ("lord-of-the-rings-the-return-of-the-king", "RAM", "OVERLOAD"),  # device: a conversation in a level reads mode 0, as the story's pictures: the logo; now the level's own object
	"2eff2558": ("lord-of-the-rings-the-return-of-the-king", "MAC", "RACE"),  # device: a pickup didn't always reach the second screen (not reproduced); START pressed again, failures retried each refresh
	"ecdc0f7c": ("lord-of-the-rings-the-return-of-the-king", "RAM", "INCOMPLETE"),  # device bug report: play read as mode 1 only, 12 elsewhere; and the stats page with points never still (a cursor)
	"ff48c5c1": ("crash-bandicoot-purple", "RAM", "INCOMPLETE"),  # device (bug report, Dec 18): "in play" was one area's state pointer: the next area went to the logo alone, the HUD on the game screen
	"5aa6409e": ("crash-bandicoot-purple", "OAM", "INCOMPLETE"),  # device (bug report, Dec 17): a fruit landing at the counter (its sparkle, the icon squashing) and the gem turning: pieces below the HUD's rows on the game screen
	"9317d087": ("crash-bandicoot-purple", "GEO", "RANGE"),  # device (the batch build 2, USA slot 5, frame on): a 240x192 picture cropped to the frame's 3:2 window: the HUD cut off
	"9317d087/2": ("crash-bandicoot-purple", "OAM", "RANGE"),  # device (the batch build 2): the crystal's glint, 16x16 at row 25, flickered on the game screen with SELECT
	"afd7424b": ("crash-bandicoot-purple", "OAM", "OVERLOAD"),  # device (the batch build, Europe and USA slot 3): a conversation's box in the HUD's tiles: broken on the game screen, part of it on the second
	"afd7424b/2": ("crash-bandicoot-purple", "TIM", "RACE"),  # device (the batch build): the HUD taken part-way down, cut off at the top
	"49196990": ("crash-bandicoot-the-huge-adventure", "OAM", "RANGE"),  # device (the batch build, USA slot 6): a time trial's RESTART TRIAL, row 130, below the choices' box: on the second screen
	"6a9943f7": ("crash-bandicoot-2-n-tranced", "OAM", "RANGE"),  # device (the batch build, USA slot 4): a time trial's RESTART TRIAL, row 130, below the choices' box: on the second screen
	"7e905a28": ("crash-bandicoot-2-n-tranced", "RAM", "INCOMPLETE"),  # device (the owner's bug reports, Dec 20, Spaced Out USA and Lagoony Tunes Europe): "in a level" was the ordinary levels' world pointer: the special levels kept the logo
	"7f3bd398": ("crash-bandicoot-2-n-tranced", "VIRT", "WRONGVAR"),  # found on the branch while making CB2-7 (Dec 20): the pause object's +8 isn't the last page: TIME TRIAL (and RELICS in the first levels) came after it and were left out
	"1fd2791c": ("crash-bandicoot-the-huge-adventure", "RAM", "OVERLOAD"),  # device (the owner's bug report, Dec 21, Final Countdown USA): "in a level" was a byte that also goes to 0 while Crash is invincible (three Aku Aku masks): the logo
	"478f4f4d": ("spyro-attack-of-the-rhynocs", "OAM", "INCOMPLETE"),  # device (the batch build): the breath changed with SELECT came up in other tiles and shapes: on the game screen, off the second
	"a70bbff9": ("spyro-2-season-of-flame", "OAM", "RANGE"),  # device (the batch build): the gem's piece comes in from the top left, x -14, outside the box: flickered on the game screen
	"1baef438": ("spyro-season-of-ice", "RAM", "INCOMPLETE"),  # device bug report: the Sparx levels (scene 3, an engine of their own) had no map; their level object read
	"43fff665": ("spyro-season-of-ice", "VIRT", "WRONGVAR"),  # device bug report: the Sparx level's "reach" changed at a key (the map made again, the logo meanwhile); the layers' own size instead
	"1c625f3a": ("spyro-2-season-of-flame", "RAM", "INCOMPLETE"),  # device bug report: an area whose scene byte is 1 had no map (only 0 counted as play)
	"65f80fa0": ("spyro-2-season-of-flame", "COPY", "STICKY"),  # device bug reports (both Season of Flame and Attack of the Rhynocs): a second area's map only the arrival screen; the copy's ROM patch left in place between maps
	"5f05f17f": ("spyro-attack-of-the-rhynocs", "RAM", "WRONGVAR"),  # device bug report: Europe's breath values differ (lightning 3), the marker indexed by its lowest bit
	"b6975f73": ("max-payne", "OAM", "INCOMPLETE"),  # device: the health figure's hurt flash (two 8x16 pieces) stayed on the game screen
	"8bf89480": ("dragon-ball-advanced-adventure", "RAM", "WRONGVAR"),  # own testing, Dec 15: the pause byte 0x03002202 was 4 in one pause and 0 in another; 0x02020682 bit 3
	"ac9c9c6c": ("dragon-ball-advanced-adventure", "GEO", "OVERLOAD"),  # device, Dec 16: the boss bar's box (to row 40) took HITS' and GO!'s tops; only the pause box's area came back
	"b469ffcf": ("dragon-ball-advanced-adventure", "TIM", "STICKY"),  # device, Dec 16: slot 6 (a stage) loaded from slot 7 (a fight) kept the fight's HUD picture: it came down only after 20 frames off, which a load never gives
	"edd6c81a": ("racing-gears-advance", "GEO", "RANGE"),  # bug report (v1.9.3, GammaOS): the weapon's icon, rows 0-23, past the top bar's rows 0-15: its bottom rows on the game screen
	"16ca836c": ("goodboy-galaxy", "OAM", "INCOMPLETE"),  # device bug report, Dec 17: the pause screen's sprites had other tiles away from the first area; nothing was taken
	"edfc4c97": ("goodboy-galaxy", "OAM", "INCOMPLETE"),  # device bug report, Dec 18: the page told by its icon's x, which moves with the page count
	"bc22f40c": ("jet-grind-radio", "OAM", "OVERLOAD"),  # device bug report, Dec 17: GRAFFITI LEFT shares palette 6 with SLEEP and RADIO; it went with them
	"381c52d1": ("jet-grind-radio", "REG", "INCOMPLETE"),  # device bug reports, Dec 18: the levels after the tutorial have no windows; DISPCNT matched only the tutorial
	"e2248629": ("yu-gi-oh-gx-duel-academy", "REG", "INCOMPLETE"),  # device (the owner's bug reports, Europe): the PDA's Edit Deck not told apart (BG1CNT 0x0209); the island showed the logo where the Status was wanted
	"a411337e": ("yu-gi-oh-gx-duel-academy", "REG", "EXACT"),  # device (the owner, USA slot 8): the island's map back from the PDA (BG3CNT 0x0007) not taken for the island
	"ed30658f": ("yu-gi-oh-gx-duel-academy", "REG", "EXACT"),  # player (GitHub issue #170, Europe): Deck Edit after a card is moved (BG1CNT 0x4308, a layer that is off) not taken for Deck Edit
	"b4d5db04": ("gunstar-super-heroes", "GEO", "INCOMPLETE"),  # device, Dec 17: the far scenery on the HUD's layer was cut off at the HUD's rows on the game screen
	"d6c526c1": ("gunstar-super-heroes", "GEO", "INCOMPLETE"),  # device bug reports, Dec 18: garbage in the HUD's old rows; conversation banner taken for the HUD
	"91caadbd": ("gunstar-super-heroes", "GEO", "INCOMPLETE"),  # device, Dec 18: garbage in the HUD's old rows, the HUD flickering back
	"aa6c4856": ("gunstar-super-heroes", "REG", "OVERLOAD"),  # device bug report, Dec 18: the sprite window is on in some rooms in play, taken for a conversation
	"139fa2d5": ("gunstar-super-heroes", "RAM", "INCOMPLETE"),  # device, Dec 18: a HUD row under the bar; the logo between areas (mode 0 there too)
	"c9d6c1af": ("gunstar-super-heroes", "RAM", "INCOMPLETE"),  # device bug report, Dec 18: the text box flag 0 at some moments of a conversation
	"f2dfd746": ("gunstar-super-heroes", "RAM", "OVERLOAD"),  # bug report, Dec 19: the mode byte a countdown in the opening, taken for a stage; and in play: a boss's explosions in the HUD's sprite rule, the text flag set in the caves
	"7dcbd066": ("densetsu-no-stafy-2", "RAM", "OVERLOAD"),  # device (the owner, Dec 23): "in a stage" is a byte that is 00 in the talks and on the boards too: the backdrop alone there
	"7dcbd066/2": ("mario-pinball-land", "PIX", "OVERLOAD"),  # found on the branch while making a door's case (Dec 23): two lawns have the same colours, so the last room's backdrop stayed
	"7dcbd066/3": ("mario-vs-donkey-kong", "OAM", "OVERLOAD"),  # device (the owner's bug report, Dec 23): the toy box's B button has the HUD's priority and rows
	"7dcbd066/4": ("ninja-five-o", "OAM", "INCOMPLETE"),  # device (the owner's bug report, Dec 23): the X over a lost hostage is a sprite in the bottom row, whose HUD is a layer
	"7dcbd066/5": ("densetsu-no-stafy-3", "GEO", "INCOMPLETE"),  # device (the owner's bug report, Dec 23): the far layer's top rows are empty in a room with a sky
	"7dcbd066/6": ("super-mario-advance-2", "GEO", "OVERLOAD"),  # found while making test states (Dec 23): a cave's moving ground is on the backdrop's layer
	"58f5aa41": ("pokemon-pinball-gbc", "PIX", "OVERLOAD"),  # device: the fades told by brightness, which a crossing and a ball by the flippers change too: play held and hurried
	"2944657f": ("advance-wars-2", "LOGO", "RACE"),  # the logo audit: the logo taken while the title faded in from white: pale
	"2944657f/2": ("konami-krazy-racers", "LOGO", "RACE"),  # the logo audit: the same
	"2944657f/3": ("breath-of-fire", "LOGO", "RACE"),  # the logo audit: one release's logo taken half faded in, before its TM was up
	"2944657f/4": ("sword-of-mana", "LOGO", "RANGE"),  # the logo audit: Japan's lettering cut off at the bottom
	"2944657f/5": ("yu-gi-oh-7-trials-to-glory", "LOGO", "RANGE"),  # the logo audit: Japan's lettering cut off at the bottom
	"95dec8b4": ("castlevania-circle-of-the-moon", "LOGO", "CONTENT"),  # the logo audit: Japan's near-black lettering cleared with the background's black
	"95dec8b4/2": ("golden-sun", "LOGO", "CONTENT"),  # the logo audit: black pixels inside the emblem see-through; Japan's subtitle outline too
	"95dec8b4/3": ("crash-bandicoot-2-n-tranced", "LOGO", "CONTENT"),  # the logo audit: the black sign and gears see-through
	"95dec8b4/4": ("river-city-ransom-ex", "LOGO", "CONTENT"),  # the logo audit: the black S in RANSOM see-through
	"26bd791f": ("fire-emblem", "LOGO", "RANGE"),  # the logo audit: the axe (Japan: the sword too) cut off at the bottom to keep the prompt or copyright line out
	"26bd791f/2": ("harvest-moon-friends-of-mineral-town", "LOGO", "RANGE"),  # the logo audit: the sign's left end cut off to keep the farmer out; Japan's last row
	"26bd791f/3": ("harvest-moon-more-friends-of-mineral-town", "LOGO", "RANGE"),  # the logo audit: Japan's last row cut off
	"26bd791f/4": ("mmbn6", "LOGO", "CONTENT"),  # the logo audit: Japan: the tops of PRESS START in the lettering
	"5b0be026": ("tony-hawks-pro-skater-2", "LOGO", "RANGE"),  # the logo audit: the mask's oval too far right: the white rim cut off; SK8's rays cut short
	"5b0be026/2": ("the-sims-bustin-out", "LOGO", "CONTENT"),  # the logo audit: the TM's T missing, the title's glow left between and under the letters
	"5b0be026/3": ("dragon-ball-z-legacy-of-goku", "LOGO", "CONTENT"),  # the logo audit: the letters' navy shadow in the mask; Europe with the USA's (R) cut out of its blue
	"b28800cc": ("eragon", "TIM", "RACE"),  # device (Dec 25): an attack's sequence taken with the health bars as it ended
	"bde74aef": ("final-fantasy-v-advance", "TIM", "RACE"),  # device (Dec 25): the party screen for a moment as the menu opened on the world map
	"ae80108c": ("final-fantasy-vi-advance", "TIM", "RACE"),  # device (Dec 25): the map taken in the menu's fade: dark after it
	"e96cb55b": ("wario-land-4", "GEO", "RANGE"),  # device (Dec 25): the countdown back on the game screen as it slid off the top
	"93a4651e": ("crash-nitro-kart", "OAM", "OVERLOAD"),  # device (Dec 25): a place name's letter taken for a dot of the map
	"798c85d4": ("sonic-advance-3", "TIM", "INCOMPLETE"),  # device (Dec 25): a ring into a part of the hub with no card: black for good
	"3e243839": ("mario-power-tennis", "LOGO", "CONTENT"),  # the logo audit: the sky layer's hole as the mask: clouds and houses along the lettering
	"3e243839/2": ("mario-golf-advance", "LOGO", "CONTENT"),  # the logo audit: the sky layer's hole as the mask: sky, trees and castle along the lettering
	"3e243839/3": ("muppet-pinball-mayhem", "LOGO", "RANGE"),  # the logo audit: another drawing's outline as the mask: MAYHEM's M and a bumper cut
	"3e243839/4": ("racing-gears-advance", "LOGO", "RANGE"),  # the logo audit: the mask inside the light rim: cut off in places
	"fa14e7e0": ("mega-man-battle-network-2", "LOGO", "CONTENT"),  # the logo audit: Japan: the grid's near-black cleared with the lettering's outline; the streak left in
	"fa14e7e0/2": ("moto-racer-advance", "LOGO", "CONTENT"),  # the logo audit: the letters' white cleared with the title's white ground
	"fa14e7e0/3": ("car-battler-joe", "LOGO", "CONTENT"),  # the logo audit: the drop shadow, burst and glove left in scraps
	"fa14e7e0/4": ("demikids", "LOGO", "CONTENT"),  # the logo audit: Japan's red dots of the do not taken for lettering; outlines picked by colour, uneven
	"fa14e7e0/5": ("crash-nitro-kart", "LOGO", "CONTENT"),  # the logo audit: the swirl between the spokes, the purple fringe left in
	"d2325861": ("breath-of-fire", "LOGO", "RANGE"),  # the logo audit: Japan: cut flat at the USA's limit, its BREATH OF FIRE layer left out
	"d2325861/2": ("mega-man-battle-network-3", "LOGO", "CONTENT"),  # the logo audit: Japan, White: the orange board left inside and round it
	"d2325861/3": ("banjo-kazooie-gruntys-revenge", "LOGO", "CONTENT"),  # the logo audit: Italy: a stray pixel far below taken for the logo
	"d2325861/4": ("dragon-ball-z-legacy-of-goku-2", "LOGO", "CONTENT"),  # the logo audit: the picture's darks taken for the lettering's outline
	"d2325861/5": ("yu-gi-oh-reshef-of-destruction", "LOGO", "CONTENT"),  # the logo audit: scraps of the kanji, eye and globe left by the letters
	"d2325861/6": ("yu-gi-oh-the-sacred-cards", "LOGO", "CONTENT"),  # the logo audit: Japan: ragged black and stone left round the letters
	"b38d2a37": ("sega-rally-championship", "LOGO", "RANGE"),  # the logo audit: the badge's lower corners and TM cut at a row
	"b38d2a37/2": ("gt-advance-3-pro-concept-racing", "LOGO", "RANGE"),  # the logo audit: Japan: the black outline cut in places
	"b38d2a37/3": ("tom-and-jerry-in-infurnal-escape", "LOGO", "CONTENT"),  # the logo audit: the shadows' brown left in; Jerry's arm out
	"b38d2a37/4": ("sonic-advance-2", "LOGO", "CONTENT"),  # the logo audit: blue pixels outside the white border
	"b38d2a37/5": ("final-fantasy-1-2-dawn-of-souls", "LOGO", "CONTENT"),  # the logo audit: the title's thin white line round black letters, with gaps
	"b38d2a37/6": ("fire-emblem", "LOGO", "CONTENT"),  # the logo audit: Japan: the see-through shadow solid black
	"b38d2a37/7": ("fire-emblem-fuuin-no-tsurugi", "LOGO", "CONTENT"),  # the logo audit: the see-through shadow solid black
	"5acae14f": ("tom-and-jerry-in-infurnal-escape", "LOGO", "CONTENT"),  # device: the outline rough and broken round the characters and the lettering
	"5acae14f/2": ("gt-advance-3-pro-concept-racing", "LOGO", "CONTENT"),  # device: the title's white left between the e and the G
	"ce23c356": ("pokemon", "LOGO", "CONTENT"),  # the logo audit: FireRed / LeafGreen in four languages: teal or salmon dots round the version name
	"ce23c356/2": ("mega-man-battle-network-4", "LOGO", "CONTENT"),  # the logo audit: dots of the background's colour round it; Japan: the background between the letters
	"ce23c356/3": ("medabots", "LOGO", "CONTENT"),  # the logo audit: Japan: green dots round it
	"ce23c356/4": ("mario-pinball-land", "LOGO", "CONTENT"),  # the logo audit: blue and green dots round its border
	"a7951651": ("mega-man-battle-network-4", "LOGO", "CONTENT"),  # device: Japan: dark red and blue specks along the emblem, the small title unreadable
	"ad47d600": ("jet-grind-radio", "LOGO", "CONTENT"),  # the logo audit: pinkish dots round it (USA), a skater's feet under it
	"ad47d600/2": ("godzilla-domination", "LOGO", "CONTENT"),  # the logo audit: Japan: a blue rim
	"ad47d600/3": ("wario-land-4", "LOGO", "CONTENT"),  # the logo audit: tan dots outside its outline
	"ad47d600/4": ("tony-hawks-pro-skater-3", "LOGO", "CONTENT"),  # the logo audit: the oval's edge ragged
	"756087e8": ("dk-king-of-swing", "LOGO", "CONTENT"),  # the logo audit: the bottom row cut off (USA, Europe)
	"756087e8/2": ("lady-sia", "LOGO", "CONTENT"),  # the logo audit: its lowest point cut off
	"756087e8/3": ("slime-morimori-dragon-quest", "LOGO", "CONTENT"),  # the logo audit: the emblem cut off at the bottom
	"756087e8/4": ("duel-masters-kaijudo-showdown", "LOGO", "CONTENT"),  # the logo audit: cut at the left, blue specks round the subtitle
	"756087e8/5": ("gunstar-super-heroes", "LOGO", "CONTENT"),  # the logo audit: crooked sides
	"756087e8/6": ("golden-sun-2", "LOGO", "CONTENT"),  # the logo audit: see-through spots and sky in it
	"756087e8/7": ("tom-clancys-rainbow-six-rogue-spear", "LOGO", "CONTENT"),  # the logo audit: its black outline incomplete
	"756087e8/8": ("gt-advance-championship-racing", "LOGO", "CONTENT"),  # the logo audit: the windscreen between the G and the T
	"756087e8/9": ("baldurs-gate-dark-alliance", "LOGO", "CONTENT"),  # the logo audit: map colours along the edge
	"756087e8/10": ("eragon", "LOGO", "CONTENT"),  # the logo audit: a ragged shadow edge
	"756087e8/11": ("mother-3", "LOGO", "CONTENT"),  # the logo audit: dark dots along the edge
	"756087e8/12": ("pokemon-mystery-dungeon-red-rescue-team", "LOGO", "CONTENT"),  # the logo audit: Japan: the black kana unreadable on black
	"9b71ec92": ("lady-sia", "LOGO", "CONTENT"),  # device: a ragged pink glow round it
	"fe190a9b": ("advance-wars-2", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/2": ("densetsu-no-stafy-3", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/3": ("duel-masters-shadow-of-the-code", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/4": ("fire-emblem", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/5": ("fire-emblem-fuuin-no-tsurugi", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/6": ("game-boy-wars-advance-1-2", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/7": ("gt-advance-3-pro-concept-racing", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/8": ("gt-advance-championship-racing", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/9": ("harvest-moon-more-friends-of-mineral-town", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/10": ("mario-kart-super-circuit", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/11": ("mario-power-tennis", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/12": ("mario-vs-donkey-kong", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/13": ("medabots", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/14": ("mega-man-battle-network", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/15": ("mega-man-battle-network-4", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/16": ("mmbn6", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/17": ("sonic-advance", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/18": ("sonic-advance-3", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/19": ("super-mario-advance", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"fe190a9b/20": ("warioware-inc", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"c3de5c43": ("densetsu-no-stafy-3", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/2": ("gt-advance-3-pro-concept-racing", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/3": ("gt-advance-championship-racing", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/4": ("harvest-moon-more-friends-of-mineral-town", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/5": ("mario-kart-super-circuit", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/6": ("mario-power-tennis", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/7": ("mario-vs-donkey-kong", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/8": ("medabots", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/9": ("mega-man-battle-network", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/10": ("mega-man-battle-network-4", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/11": ("mmbn6", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/12": ("sonic-advance", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/13": ("sonic-advance-3", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"c3de5c43/14": ("super-mario-advance", "LOGO", "CONTENT"),  # device: its outline cut into by the stray pixels' removal
	"092ffaa7": ("harvest-moon-more-friends-of-mineral-town", "LOGO", "CONTENT"),  # device: black dots in its letters, holes in the title's art
	"092ffaa7/2": ("super-mario-advance", "LOGO", "CONTENT"),  # device: stray pixels left on Japan's
	"4e16125c": ("super-robot-taisen-original-generation", "LOGO", "RANGE"),  # device (the owner, side build 22): all three logos cut at the top or bottom
	"4e16125c/2": ("super-robot-taisen-original-generation", "LOGO", "CONTENT"),  # device (the owner, side build 22): Japan's blue line round the ring
	"1b1084c4": ("super-robot-taisen-original-generation-2", "RAM", "WRONGVAR"),  # device (the owner, side build 3): the hover bar stayed on the battleship (0x02000850 isn't an aiming flag)
	"1b1084c4/2": ("super-robot-taisen-original-generation-2", "RAM", "RACE"),  # device (the owner, side build 3): the hover bar showed for a frame (the test read after the frame it came)
	"3bf2a2ab": ("mega-man-zero", "GEO", "INCOMPLETE"),  # device: sprites behind the hidden health bar lost a bar-shaped piece
	"43ab2aa9": ("mega-man-zero", "GEO", "INCOMPLETE"),  # review: a longer health bar starts higher
	"43ab2aa9/2": ("mega-man-zero", "RAM", "RACE"),  # review: the tile map emptied for a frame in a slowdown
	"43ab2aa9/3": ("mega-man-zero", "RAM", "INCOMPLETE"),  # review: an opening with no title before it
	"97bc5718": ("boktai-the-sun-is-in-your-hand", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/2": ("car-battler-joe", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/3": ("castlevania-aria-of-sorrow", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/4": ("crash-bandicoot-2-n-tranced", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/5": ("crash-nitro-kart", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/6": ("demikids", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/7": ("densetsu-no-stafy", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/8": ("final-fantasy-tactics-advance", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/9": ("goodboy-galaxy", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/10": ("madagascar", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/11": ("mario-and-luigi-superstar-saga", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/12": ("mario-golf-advance", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/13": ("mario-pinball-land", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/14": ("mega-man-battle-network-3", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/15": ("mmbn6", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/16": ("moto-racer-advance", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/17": ("sonic-pinball-party", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/18": ("spyro-attack-of-the-rhynocs", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/19": ("wario-land-4", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/20": ("warioware-twisted", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/21": ("yu-gi-oh-gx-duel-academy", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"97bc5718/22": ("yu-gi-oh-reshef-of-destruction", "LOGO", "CONTENT"),  # the owner's list: stray pixels outside its outline
	"d5c030f1": ("boktai-the-sun-is-in-your-hand", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/2": ("car-battler-joe", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/3": ("castlevania-aria-of-sorrow", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/4": ("crash-bandicoot-2-n-tranced", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/5": ("crash-nitro-kart", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/6": ("demikids", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/7": ("densetsu-no-stafy", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/8": ("final-fantasy-tactics-advance", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/9": ("goodboy-galaxy", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/10": ("madagascar", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/11": ("mario-and-luigi-superstar-saga", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/12": ("mario-golf-advance", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/13": ("mario-pinball-land", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/14": ("mega-man-battle-network-3", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/15": ("mmbn6", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/16": ("moto-racer-advance", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/17": ("sonic-pinball-party", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/18": ("spyro-attack-of-the-rhynocs", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/19": ("wario-land-4", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/20": ("warioware-twisted", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/21": ("yu-gi-oh-gx-duel-academy", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/22": ("yu-gi-oh-reshef-of-destruction", "LOGO", "CONTENT"),  # device (the owner, Dec 26): stray pixels left or a worse outline after 97bc5718
	"d5c030f1/23": ("yu-gi-oh-the-sacred-cards", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/24": ("cruisn-velocity", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/25": ("custom-robo-gx", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/26": ("gt-advance-3-pro-concept-racing", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/27": ("gt-advance-2-rally-racing", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/28": ("max-payne", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/29": ("muppet-pinball-mayhem", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/30": ("pokemon-pinball", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/31": ("river-city-ransom-ex", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/32": ("tales-of-phantasia", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/33": ("zelda-the-minish-cap", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/34": ("gt-advance-championship-racing", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/35": ("mario-power-tennis", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"d5c030f1/36": ("harry-potter-and-the-prisoner-of-azkaban", "LOGO", "CONTENT"),  # the owner's list: a rough or broken outline
	"33663582": ("castlevania-aria-of-sorrow", "LOGO", "CONTENT"),  # device (the owner, Dec 27): the subtitle's band cut into
	"33663582/2": ("pokemon-pinball", "LOGO", "CONTENT"),  # device: a notch at the top of the P, Europe only
	"aa23ec89": ("ace-combat-advance", "LOGO", "RANGE"),  # device (the owner, Dec 29): the E's middle bar, painted in grey, lost
	"48dcdaae": ("crash-bandicoot-purple", "RAM", "WRONGVAR"),  # a recorded run: the "place" was the music's pattern: minigames' counts on neither screen
	"48dcdaae/2": ("crash-bandicoot-purple", "RAM", "WRONGVAR"),  # a recorded run: the same value as the area: another backdrop at each part of the tune
	"48dcdaae/3": ("crash-bandicoot-purple", "TIM", "RACE"),  # a recorded run: four tries in a fade put the next off for ten seconds in a new world
	"48dcdaae/4": ("max-payne", "OAM", "INCOMPLETE"),  # a recorded run: the hurt flash's pieces at x 0 stayed on the game screen
	"48dcdaae/5": ("max-payne", "PIX", "OVERLOAD"),  # a recorded run: an explosion's red flash read as a fade to black
	"48dcdaae/6": ("wario-land-4", "OAM", "OVERLOAD"),  # a recorded run: the Golden Diva's mask in the HUD's rows and palette
	"48dcdaae/7": ("duke-nukem-advance", "TIM", "STICKY"),  # a recorded run: the page as dark through a conversation as the fade before it left it
	"48dcdaae/8": ("duke-nukem-advance", "RAM", "OVERLOAD"),  # a recorded run: 8 frames of play in the black before a level's conversation: no logo
	"d23b5b46": ("duke-nukem-advance", "OAM", "INCOMPLETE"),  # a recorded run: the key cards' lights, a palette each, stayed on the game screen
	"64d23205": ("sonic-advance-2", "TIM", "STICKY"),  # a recorded run: the last card through the next acts when cards are skipped
	"64d23205/2": ("sonic-advance-2", "OAM", "INCOMPLETE"),  # a recorded run: the counters' tiles differ in most boss fights and the demo
	"64d23205/3": ("sonic-advance-2", "REG", "INCOMPLETE"),  # a recorded run: a layer off in Sky Canyon's boss fight and Egg Utopia's space: the logo
	"64d23205/4": ("sonic-advance-2", "PIX", "INCOMPLETE"),  # a recorded run: the counters white in a flash to white
	"64d23205/5": ("spyro-season-of-ice", "COPY", "INCOMPLETE"),  # a recorded run: a text box up as the map is made, its strips on every screen of it
	"64d23205/6": ("spyro-season-of-ice", "VIRT", "STICKY"),  # a recorded run: a Sparx level's pointer kept after it: a stray picture through flights
	"ddcc372b": ("mega-man-battle-network", "COPY", "RACE"),  # a recorded run: a map made while the game still walks him in: most of it missing
	"ddcc372b/2": ("mega-man-battle-network", "RAM", "INCOMPLETE"),  # a recorded run: the last status through the credits
	"29fd4957": ("dk-king-of-swing", "REG", "EXACT"),  # a recorded run: BG2 off while a boss's wall scrolls: the game jumped to the top screen
	"29fd4957/2": ("dk-king-of-swing", "COPY", "RANGE"),  # a recorded run: BG2's row stopped at 0 in the copy near a level's top
	"29fd4957/3": ("banjo-kazooie-gruntys-revenge", "OAM", "OVERLOAD"),  # a recorded run: anything in the name's palette near the foot of the screen taken for the name, and hidden
	"29fd4957/4": ("banjo-kazooie-gruntys-revenge", "RAM", "INCOMPLETE"),  # a recorded run: the status through the credits
	"29fd4957/5": ("mega-man-battle-network-2", "TIM", "RACE"),  # a recorded run: a map asked for mid pad jump given up for good
	"29fd4957/6": ("mega-man-battle-network-2", "PIX", "OVERLOAD"),  # a recorded run: his head cut out by a backdrop color the game puts back in an alarm
	"7d0d3224": ("pokemon-trading-card-game", "TIM", "STICKY"),  # a recorded run: the last card up to a second over the next room: the logo looked for twice a second, and a room loading is busy
	"7d0d3224/2": ("pokemon-trading-card-game", "RAM", "INCOMPLETE"),  # a recorded run: the last card into the opponent's turn: it "thinks" with no screen waiting
	"7d0d3224/3": ("pokemon-trading-card-game", "RAM", "INCOMPLETE"),  # a recorded run: the card before up while the next Legendary Card is announced: that screen draws no frames
	"8c43e77a": ("shining-soul-ii", "TIM", "RACE"),  # device: the HUD on the game screen for its first frame (slot 3)
}

# Read with the rest and found not to be rule fixes (new games, owner's changes, refactors, polish):
# tools/rulerisk/mine.py leaves them out.
REVIEWED_NOT_FIXES = {
	"5f3f093a",  # the Dec 20 batch: the game added, the owner's asks
	"02bfc831", "08084631", "08795921", "0a8e2e3f", "0a9f1983", "0e1e0a9a", "0ec43a88", "0ee5a98c",
	"0eea842e", "0f4d5d41", "1223f03f", "132d9594", "15c9e252", "16e5042a", "182187bd", "19318426",
	"1b98615a", "1c782449", "1e655764", "21feb2cf", "225b4718", "25b2061f", "28b618ca", "28eb891a",
	"2a421f4b", "2b5ce23d", "2c1ace43", "2d0598c6", "2d172885", "2d19e784", "2de69b88", "2fbc2760",
	"79e3e6cf", "9de19c0f", "92f0d480",  # the Dec 20 batch: the game added, the owner's asks
	"30494fb8", "30a435a2", "36807a96", "38005553", "3824e6b0", "38f99de5", "39c249d1", "3a29b2ff",
	"3d842b58", "3e395738", "3e77f60c", "43e379c5", "4d4dc1e9", "4d53e8ce", "50064612", "52ede17a",
	"5316054f", "531ebfd7", "559a7d9a", "562757e1", "56e439eb", "587bc46b", "58f69454", "5c0c3bf5",
	"5fe414d8", "6016836f", "604ec534", "60ebcb04", "621543e2", "623bba09", "6362e676", "642c0841",
	"7d2c54ac", "10323972",  # the Dec 20 batch: the game added, the owner's asks
	"652e6d92", "6562e68f", "6d8cc16f", "6fb86f8b", "72e6d5b6", "730da325", "73d2cc9c", "74aabde8",
	"76425418", "7a8f6660", "7bcb611e", "7fc76fd6", "80bc0b1e", "812055c7", "83a06233", "8957a1f0",
	"89c8ebe3", "8aa2d8df", "8ad967e8", "8b019f86", "8c46179e", "8c9ee902", "8cfe359a", "8e3eac88",
	"8e66856f", "8f259e96", "90b8105d", "91ef306c", "940062fe", "95ae482e", "96854a66", "96d522e6",
	"3e461e75",  # the Dec 20 batch: the game added, the owner's asks
	"971559a1", "9904a5cb", "999df010", "9b634f62", "9b8a2ccc", "9ccaa9fc", "9e0ffe22", "9f04e0e4",
	"a067c9af", "a14b0545", "a173cffa", "a36552c9", "a4087c2c", "a4605e76", "a5a1c046", "a62aa40c",
	"a64b0460", "a815c29a", "a8ad6ea5", "a99d2839", "a9efef13", "ae17d870", "aee232e2", "b09d01c4",
	"b10dbc5f", "b4349fa9", "b48988b5", "b5d91994", "b64965de", "b68493a5", "b8144757", "ba2ee3b0",
	"bd6c3719", "c283ff63", "c3de3bec", "c5fcb26f", "c6b2a3e4", "ca28e3c6", "cfb237f5", "d170d195",
	"d2267652", "d37d57a6", "d48cff60", "d4a06a76", "d569fd63", "d5cc67c1", "d6bde394", "d6c86877",
	"d737b31c", "d7ab7e4d", "e122c5a2", "e715b45a", "e76437fb", "e83c279e", "e9f92977", "eb1e24b4",
	"ee6ef9bb", "ef719684", "f00145ba", "f30dbf69", "f4d6aca1", "fada9c4e", "fc63a054", "fe6b30be",
}


FIX_DETAIL = {
	"26bc6cfd": dict(rule="YTT-2", fix="sturdy"),  # told by the HUD itself, not by Yoshi's sprite
	"42d40187": dict(rule="YTT-9", fix="sturdy"),  # every HUD design's sprites, listed from the game
	"42d40187/2": dict(rule="YTT-2", fix="sturdy"),  # the game's own HUD object
	"104b742f": dict(rule="MAD-4", fix="sturdy"),  # the play's place in its row, whatever the row
	"104b742f/2": dict(rule="MAD-4", fix="sturdy"),  # the letters' own two colours
	"a9dcf0cc": dict(rule="MMBN3-7", fix="sturdy"),  # forgotten as a state loads, not told by the cursor alone
	"fa51831e": dict(rule="MMBN3-6", fix="patch"),  # two settling frames, not four
	"fa51831e/2": dict(rule="MMBN-6", fix="sturdy"),  # the map's memory kept while the game's played
	"38733a50": dict(rule="HHG-5", fix="sturdy"),
	"38733a50/2": dict(rule="HHG-7", fix="sturdy"),
	"13f1ad5c": dict(rule="MMBN-7", fix="sturdy"),  # the hidden copy lent, no third one
	"3e7f4df5": dict(rule="FT-7", fix="sturdy"),  # a town told from a battle by the unit table, the game's own units, not the mode byte alone
	"f7092af7": dict(rule="RSD-4", fix="sturdy"),  # the title layer's palette indices instead of colours
	"32d491b2": dict(rule="RSD-4", fix="sturdy"),  # a mask along the lettering's outlines
	"95ff6f42": dict(rule="YSC-4", fix="sturdy"),  # a mask along the lettering's outlines
	"0da02fd6": dict(rule="HRR-4", fix="sturdy"),
	"a1d5416b": dict(rule="YSC-9", fix="sturdy"),  # the duel and walking screens told apart by their registers
	"b74eeb52": dict(rule="RSD-9", fix="sturdy"),  # the duel and walking screens told apart by their registers
	"8640d750": dict(rule="TOP-2", fix="sturdy"),  # the logo with the menu open, no picture taken from it
	"242f9d60": dict(rule="PMC-1", fix="patch"),  # the four logos queued at start
	"242f9d60/2": dict(rule="PMC-2", fix="patch"),  # the banner's edge colour cleared all round
	"3707cf03": dict(rule="PMC-6", fix="patch"),  # round 2's camera and maze handled too
	"97dea2c0": dict(rule="PMC-8", fix="patch"),  # Japan's addresses beside the others'
	"dac22297": dict(rule="HHB-4", fix="sturdy"),
	"39c5231d": dict(rule="PMC-8", fix="sturdy"),  # the point the game places its characters from moved in the copy as its camera is
	"fff68f52": dict(rule="PMC-8/score", fix="patch"),  # a fallback, the cause not found
	"8640d750/2": dict(rule="TOP-7", fix="patch"),  # the flag's address by the release
	"b335a76b": dict(rule="TOP-3", fix="patch"),  # no picture while darkened (BLDCNT and BLDY)
	"b335a76b/2": dict(rule="TOP-3", fix="patch"),  # a battle told by its registers
	"bdf6353a": dict(rule="SMBJ-3", fix="patch"),  # two menu checks running
	"bdf6353a/2": dict(rule="SMBJ-3", fix="sturdy"),  # DISPCNT bit 5 beside the mode
	"431b71a5": dict(rule="SMBJ-1", fix="sturdy"),  # taken once a preview; the wipe over when its black stops shrinking
	"97da3de7": dict(rule="YTT-2", fix="sturdy"),  # the sky and Yoshi a still taken as the level comes up
	"a4d1caf6": dict(rule="YTT-9/apples", fix="patch"),  # by place, size and palette
	"072f2bcd": dict(rule="YTT-9/fill", fix="sturdy"),  # the level's own height and camera
	"072f2bcd/2": dict(rule="YTT-9/fill", fix="sturdy"),  # the playfield's camera
	"3f56b37e": dict(rule="YTT-2", fix="patch"),  # held 20 frames
	"3f56b37e/2": dict(rule="YTT-9/fill", fix="patch"),  # one colour per level
	"92201d2c": dict(rule="YTT-9/apples", fix="patch"),  # any palette
	"92201d2c/2": dict(rule="YTT-9/fill", fix="sturdy"),  # by the renderer's own per-pixel layer flags
	"92201d2c/3": dict(rule="YTT-2", fix="patch"),  # the bar held while mostly cleared
	"92201d2c/4": dict(rule="YTT-2", fix="sturdy"),  # a stage told by the level's header
	"11f4e2da": dict(rule="YTT-9", fix="patch"),  # held only while BG3 and the layers are the level's; dropped on a black palette
	"11f4e2da/2": dict(rule="YTT-9/fill", fix="sturdy"),  # the fill's palette entry, read each frame
	"d03fd0db": dict(rule="YTT-2", fix="sturdy"),  # dimmed by the palette's brightness
	"d03fd0db/2": dict(rule="YTT-2", fix="patch"),  # taken again as the colours brighten
	"d03fd0db/3": dict(rule="YTT-9", fix="patch"),  # the registers and the level header too
	"6df537db": dict(rule="YTT-9/fill", fix="sturdy"),  # the fill gone: the bar redrawn on the game screen from its own pixels
	"a5843f8a": dict(rule="SMBJ-7", fix="sturdy"),  # the label by palette, size and place, not its tile
	"485846a5": dict(rule="SMBJ-1", fix="sturdy"),  # the preview told from the Ready by the HUD, not a RAM byte
	"236dbb6d": dict(rule="SMBJ-1", fix="sturdy"),  # the floor's own number in the room key; taken while the preview is up
	"c173433a/3": dict(rule="TGR-4", fix="sturdy"),  # taken once the game's own fade (BLDY) is done
	"c173433a/2": dict(rule="TGR-4", fix="patch"),  # the label's shape and the flag's corner added
	"c173433a": dict(rule="TGR-1", fix="sturdy"),  # the clear pixels black (logo.clearBlack)
	"8af78259": dict(rule="TJ-1", fix="patch"),  # a mask with Tom and Jerry, the rings out
	"c5975d0b": dict(rule="TJ-3", fix="sturdy"),  # the setter's check accepts it already blanked
	"c5975d0b/2": dict(rule="TJ-3", fix="sturdy"),  # maps only while the lives head shows
	"e15a232f": dict(rule="TJ-7", fix="sturdy"),  # a still of the arena instead of a map
	"e15a232f/2": dict(rule="TJ-3/edges", fix="patch"),  # a table of the levels' walls
	"e15a232f/3": dict(rule="TJ-4", fix="patch"),  # taken once lit and unchanged for 8 frames
	"441b777a": dict(rule="TJ-6", fix="patch"),  # play held 60 frames after the head, menus told apart
	"441b777a/2": dict(rule="TJ-3/edges", fix="patch"),  # one more level in the walls table
	"7e425a3d": dict(rule="TJ-6", fix="patch"),  # a third box
	"23c1cda4": dict(rule="TJ-3", fix="sturdy"),  # the game's own camera move fed the walk's steps
	"db189f2c": dict(rule="MRA-3", fix="patch"),  # row 0 drawn as row 1 while split
	"68d4bb61": dict(rule="SR-3", fix="sturdy"),  # the snow told by its palette (hud.key)
	"991d0bfb": dict(rule="TOCA-2", fix="sturdy"),  # the needle told by its own palette entry (hud.key)
	"3200f7ce": dict(rule="TOCA-2", fix="sturdy"),  # the HUD's sprites told by their tiles too
	"e4556ad4": dict(rule="TT-11", fix="sturdy"),  # the shop told by its missing corner arrows over 20 frames; faded black held
	"79b3d920": dict(rule="TT-5", fix="sturdy"),  # a level told by its map's layers, a conversation by window 0; the word not read
	"5692a079": dict(rule="KTT-1", fix="patch"),  # the sky by a flood from the edges
	"5a05278a": dict(rule="KTT-4", fix="patch"),  # the fall spread over frames
	"69155b6c": dict(rule="KTT-3", fix="sturdy"),  # the stick's rest at start taken as its centre
	"56396bcc": dict(rule="POTD-2", fix="sturdy"),  # a buffer for each copy
	"d7a10be2": dict(rule="SLM-2", fix="sturdy"),  # the sub-scene alone, checked across rooms
	"d7a10be2/2": dict(rule="SLM-6", fix="sturdy"),  # the logo only away from play
	"d7a10be2/3": dict(rule="SLM-5", fix="patch"),  # the walking pages stand in for ten seconds
	"11a7c243": dict(rule="SFA-3", fix="sturdy"),  # the HUD told apart by its palette (0) and the portraits' own shape and place, not by tile alone
	"c73a70e8": dict(rule="MGA-4", fix="sturdy"),  # the wind's rule told apart from the prompt by shape
	"00242f6a": dict(rule="MGA-5", fix="patch"),  # the onWith box narrowed
	"9167efed": dict(rule="MGA-2/strokes", fix="patch"),  # the blinking strokes held for half a second
	"51ad2202": dict(rule="MGA-7", fix="patch"),  # the window check dropped (the HUD in the player's own layout view)
	"062ee98f": dict(rule="MGA-2/count", fix="patch"),  # a rule of its own for the count
	"062ee98f/2": dict(rule="MGA-2/impact", fix="patch"),  # the box made wider
	"062ee98f/3": dict(rule="MGA-2/fade", fix="sturdy"),  # held while the game's own fade register is on
	"fcbebb52": dict(rule="MGA-7/putt", fix="sturdy"),  # the game's own control byte instead of the phase
	# Classified Dec 7, 2026 from each commit's message (branch rule-risk-records): sturdy when the rule
	# now leans on the game's own state, another method or a told-apart shape; patch when the same
	# method was widened, narrowed or extended; a region's own address is a patch with a /region part.
	# Rules with no part where the fixes were to the same thing, so a later one makes an earlier fragile.
	"ccc0336b": dict(rule="MPT-4", fix="patch"),  # the pixel test narrowed to want the heads at both edges
	"c3282202": dict(rule="MPT-4", fix="sturdy"),  # the band forgets its score on every jump (twins_jump)
	"7626b01c": dict(rule="MPT-5", fix="patch"),  # the court's layer added to the register check
	"7626b01c/2": dict(rule="MPT-2", fix="sturdy"),  # a copy off its row now noticed, the last picture kept
	"7626b01c/3": dict(rule="MPT-2", fix="sturdy"),  # the top copy cut by the game's own window copy
	"645af1b7": dict(rule="MF-6/jp", fix="patch"),  # Japan's address
	"851bfb44": dict(rule="MF-8", fix="sturdy"),  # the capture moves to the frame with more sprites up
	"adc830a9": dict(rule="MMBN4-6", fix="sturdy"),  # the copy reopened when the ROM changes
	"3368f45c": dict(rule="M12-5", fix="patch"),  # a wait after closing a menu
	"18868e74": dict(rule="SMT2-3", fix="patch"),  # the arrows' tiles hidden
	"455c4a9b": dict(rule="PMD-2", fix="patch"),  # column 0 put back
	"11468587": dict(rule="PK-3", fix="sturdy"),  # the Bag searched by its tabs
	"be8e6d21": dict(rule="DMK-5", fix="sturdy"),  # sprites left out by palette instead of clearing black
	"60948930": dict(rule="DMK-5", fix="patch"),  # edgeClear
	"51361374": dict(rule="DMSL-7", fix="sturdy"),  # the game's own duel byte, SELECT's page checked
	"51361374/2": dict(rule="DMSL-1", fix="sturdy"),  # the list needs the duel byte at 1 and no fade
	"f972d29c": dict(rule="DMSL-3", fix="sturdy"),  # the game's own turn variable
	"b0d0a2d8": dict(rule="YWC-1", fix="patch"),  # one more state value
	"69176fde": dict(rule="YWC-8", fix="patch"),  # more state values
	"07708cb7": dict(rule="PK-3", fix="patch"),  # A for the full view
	"3c31d4ce": dict(rule="TMC-7", fix="sturdy"),  # the head put back in the game's sprite table
	"2ad0f12c": dict(rule="KKR-2", fix="sturdy"),  # the HUD goes by the registers alone; the scenery waits for the swing counter on its own (hud.backdropWhen)
	"2ad0f12c/2": dict(rule="KKR-3", fix="patch"),  # one more sprite rule: the item (tile 448, palette 13) with the HUD
	"2ad0f12c/3": dict(rule="KKR-2", fix="patch"),  # the frame's rule widened from the first row to the whole list
	"38ef1475": dict(rule="TMC-5", fix="patch"),  # the hide rule's rows widened
	"8c6ff745": dict(rule="PK-3", fix="sturdy"),  # the Key Items list hashed before searching
	"885b99de": dict(rule="PK-6", fix="sturdy"),  # the hidden copy backs out of open menus
	"32f9081f": dict(rule="FF4-8", fix="sturdy"),  # the spell order written on the hidden copy
	"a95df1e7": dict(rule="FF6-7", fix="sturdy"),  # battles by the display registers, not a sticky byte
	"afdaa7e6": dict(rule="FF4-4", fix="sturdy"),  # the map cast from one menu opening
	"8b811eff": dict(rule="SMT-3", fix="sturdy"),  # waits for the step to finish and the map to hold
	"b49ab61f": dict(rule="FF4-6", fix="sturdy"),  # a menu already open isn't opened again
	"c0332dfb": dict(rule="SMT-8", fix="patch"),  # the box made exact
	"bcf280e1": dict(rule="FV-3", fix="sturdy"),  # the game's room number
	"535e0379": dict(rule="FF-11/jp", fix="patch"),  # Japan's map pieced together
	"8e8c8166": dict(rule="FF-4", fix="sturdy"),  # the party's mark followed, not a sprite slot
	"22bacc65": dict(rule="BK-2", fix="sturdy"),  # a pointer set wherever Banjo is about
	"1783327d": dict(rule="PP-15", fix="patch"),  # button steps past the language menu
	"2a0dc15f": dict(rule="LS-6", fix="sturdy"),  # HUD pieces told by how the game groups them
	"a2bb4e1c": dict(rule="ML-7", fix="patch"),  # the halfword narrowed
	"01b51355": dict(rule="MMBN2-2", fix="sturdy"),  # two takes, the steady one kept
	"8a20bc1e": dict(rule="BGD-11", fix="patch"),  # the X's pixels narrowed
	"61630a0c": dict(rule="GZD-8", fix="sturdy"),  # the tags take the game's own fade
	"a3b55b30": dict(rule="FF-4", fix="patch"),  # three tries, the last picture kept
	"0cb0f5dc": dict(rule="MVDK-6", fix="sturdy"),  # the game's own playing flag
	"82c49b0d": dict(rule="MMBN2-2", fix="patch"),  # the probe moved
	"681432f0": dict(rule="M3-10", fix="patch"),  # the bit counts only in some modes
	"bd35cf31": dict(rule="M3-11", fix="patch"),  # two more mode values
	"cab2f51e": dict(rule="SMM-2", fix="patch"),  # the register check loosened
	"1182bce3": dict(rule="FZM-4", fix="patch"),  # the box widened
	"1ceb151e": dict(rule="ML-5", fix="patch"),  # one more palette
	"a9f18517": dict(rule="ML-2/jp", fix="patch"),  # Japan's address
	"f4f8687f": dict(rule="MMBN-1", fix="patch"),  # one more state value
	"e0a1bd9b": dict(rule="BP-10", fix="patch"),  # the heads' tiles kept to the HUD's range (44-143)
	"e0a1bd9b/2": dict(rule="BP-10", fix="sturdy"),  # the heads told by being plain sprites, not by a tile range that moves
	"e0a1bd9b/3": dict(rule="BP-4", fix="sturdy"),  # the backdrop taken by the game's own pitch value, not at fixed rows
	"e0a1bd9b/4": dict(rule="BP-10", fix="sturdy"),  # every HUD rule plain sprites only
	"e0a1bd9b/5": dict(rule="BP-4", fix="patch"),  # backdropFresh: dropped as the split comes on, the new one fades in
	"e0a1bd9b/6": dict(rule="BP-4", fix="patch"),  # backdropHud with backdropHudMax: the HUD and the scenery fade in together
	"e0a1bd9b/7": dict(rule="BP-4", fix="sturdy"),  # the backdrop taken again from the loaded moment, not kept from the last one
	"ffa90a7c": dict(rule="MMBN-6", fix="sturdy"),  # MegaMan's height allowed for
	"e373e703": dict(rule="MMBN-6", fix="sturdy"),  # a new map waits for a settled area
	"b536c78d": dict(rule="ER-8", fix="patch"),  # the strip one row taller
	"8fd4ffd9": dict(rule="GT3-6", fix="patch"),  # the boxes widened
	"7542cec1": dict(rule="MMBN-6/eu", fix="patch"),  # the walk's domain widened
	"bc53cdcc": dict(rule="MPM-2", fix="sturdy"),  # a ready probe on the game's mode
	"a4ada125": dict(rule="NFO-2", fix="sturdy"),  # the game's own demo flag
	"da0086fe": dict(rule="NFO-3", fix="patch"),  # a case for one stage
	"33a48e63": dict(rule="MPM-2", fix="sturdy"),  # a camera target the game never touches
	"94b46b2d": dict(rule="NFO-1", fix="patch"),  # the mask
	"4b4f5463": dict(rule="MMBN-4", fix="sturdy"),  # the custom screen by its scroll, not the battle's step
	"277a40e8": dict(rule="MMBN-2", fix="sturdy"),  # the counter taken from a BG0-only frame
	"d88f5eb2": dict(rule="MMBN-7", fix="sturdy"),  # the text area is the box's whole inside
	"d88f5eb2/2": dict(rule="MMBN4-7", fix="sturdy"),  # the ink must be a dark grey
	"62f8cc64": dict(rule="TO-17", fix="patch"),  # HELP only with the world map under it
	"62f8cc64/2": dict(rule="TO-11", fix="sturdy"),  # waits for the roster
	"a92989aa": dict(rule="TO-14/jp", fix="patch"),  # Japan's address
	"73ef10be": dict(rule="TO-14", fix="patch"),  # one more byte for the win
	"b68f4729": dict(rule="TO-8", fix="sturdy"),  # the unit from the cursor's square in memory
	"55ced0c9": dict(rule="TO-12", fix="patch"),  # a failed capture brings the logo there
	"69bc0fb6": dict(rule="EDS-1", fix="sturdy"),  # the right state byte
	"345370b4": dict(rule="EDS-10", fix="sturdy"),  # the command bar's own sprites per release
	"0201f8a4": dict(rule="EDS-5", fix="sturdy"),  # waits for the commands instead of fixed frames
	"d1fd7856": dict(rule="FT-13", fix="sturdy"),  # the units' turn counters hashed
	"36d40dbf": dict(rule="SM4-8/slide", fix="patch"),  # held while the bar slides
	"2477f5e6": dict(rule="SM4-11", fix="sturdy"),  # the game's own fade and palette steps
	"2cec2121": dict(rule="SM4-10", fix="patch"),  # the display probe narrowed
	"3d17695c": dict(rule="FZM-6", fix="patch"),  # display mode 2 added
	"1ebab725": dict(rule="SA3-3", fix="patch"),  # the HUD held off through the card
	"c5b29a74": dict(rule="WL4-9", fix="sturdy"),  # waits for the countdown in its place
	"32253437": dict(rule="ML-5", fix="sturdy"),  # the results by their own panel, not a scratch word
	"252d5ee9": dict(rule="CNS-3", fix="patch"),  # the middle box widened to the smoke's window
	"252d5ee9/2": dict(rule="CNS-2", fix="sturdy"),  # the HUD goes by the registers alone; the scenery waits for BLDY 0 on its own (hud.backdropWhen)
	"252d5ee9/3": dict(rule="CNS-3", fix="patch"),  # the portrait's box widened to row 99 (nothing else lies there)
	"252d5ee9/4": dict(rule="CNS-3", fix="sturdy"),  # told by the box's own tiles in the map (a `when` probe), not by a taller rectangle
	"252d5ee9/5": dict(rule="CNS-3", fix="sturdy"),  # no detection of the box: one move, the same every frame
	"252d5ee9/6": dict(rule="CNS-2", fix="patch"),  # the HUD held back with hud.backdropHud
	"cdb32daa": dict(rule="ML-2", fix="sturdy"),  # the game's own scene bytes
	"625a5ffe": dict(rule="ML-2", fix="sturdy"),  # another screen variable (a DMA count after all)
	"05401f27": dict(rule="SM4-9", fix="patch"),  # one more condition
	"bb1a5690": dict(rule="LS-6", fix="patch"),  # the counts' places widened
	"9d714084": dict(rule="HM-1", fix="sturdy"),  # fails at once in a mosaic or with the layers off
	"97d01b7b": dict(rule="SA2-2", fix="patch"),  # the tile range widened
	"9b63d83e": dict(rule="FZM-2", fix="sturdy"),  # the HUD's own state byte
	"ec620602": dict(rule="FZM-2", fix="patch"),  # more modes
	"bdb2ff7a": dict(rule="SA3-3", fix="sturdy"),  # the card told apart by priority
	"a06ca3e8": dict(rule="SM4-8", fix="patch"),  # the probe's range widened
	"a06ca3e8/2": dict(rule="SM4-8/box", fix="sturdy"),  # World-e's map's own state
	"6795e48a": dict(rule="SM4-8/box", fix="sturdy"),  # the Level Card route (on a byte that wasn't the box)
	"a4a48b03": dict(rule="SM4-5", fix="patch"),  # the shadow's rim left out
	"56d2b1ce": dict(rule="SM4-1", fix="sturdy"),  # the inventory by its edges, any colour set
	"f11ba56c": dict(rule="ZL-8", fix="sturdy"),  # bytes and scroll together, R first
	"374d579b": dict(rule="GS2-5", fix="sturdy"),  # the logo copy's ROM patched to have a save
	"8b177c5c": dict(rule="LS-2", fix="sturdy"),  # the level byte
	"527167fe": dict(rule="ZL-7", fix="patch"),  # the past's maps listed
	"aadd514d": dict(rule="GS2-1", fix="patch"),  # fixed corner pixels blacked
	"cc56d74e": dict(rule="FT-14/info", fix="patch"),  # a colour share check
	"d8b0881a": dict(rule="FT-14", fix="sturdy"),  # the world map by its own BG setup
	"5b806da7": dict(rule="FT-14", fix="patch"),  # one more FT_MODE value
	"caae94ae": dict(rule="FT-8", fix="sturdy"),  # the Status from the unit's menu itself
	"4e87d3b1": dict(rule="FT-9", fix="sturdy"),  # one column when two don't fit
	"7aa846ab": dict(rule="SA-2", fix="sturdy"),  # the name taken from its own best frame
	"bc2beb51": dict(rule="AW-1/eu", fix="patch"),  # Europe's routines
	"543a4f0c": dict(rule="LS-6", fix="patch"),  # boxes where the pieces are
	"59dbc9d8": dict(rule="KHC-1", fix="sturdy"),  # SELECT opens the World Map, checked by its own pixels
	"b378b3bc": dict(rule="SA2-7", fix="patch"),  # the display check loosened
	"25d205a3": dict(rule="DR-10", fix="patch"),  # backGrabbed kept through a rewind
	"a3ebd423": dict(rule="LS-2", fix="patch"),  # probes on the pause screen's rows
	"9f34b7be": dict(rule="KHC-1", fix="sturdy"),  # hidden by palette and priority, whatever the tile
	"3e688972": dict(rule="FZ-4", fix="patch"),  # rules narrowed
	"a1c05937": dict(rule="FZ-4", fix="patch"),  # the box widened
	"f43953bf": dict(rule="DBZ-4", fix="sturdy"),  # memory probes as the frame starts drawing
	"7c1f7579": dict(rule="DBZ-4", fix="patch"),  # what SELECT adds to BG0
	"eb84b6ff": dict(rule="SPP-2", fix="sturdy"),  # copies reload from the game's own tile copy
	"c86c0871": dict(rule="SPP-1", fix="patch"),  # rows extended
	"167e3682": dict(rule="SMM-3", fix="sturdy"),  # the screen's handler
	"167e3682/2": dict(rule="SMM-3", fix="sturdy"),  # the screen's handler
	"fd3cb867": dict(rule="TO-8/jp", fix="patch"),  # Japan's addresses
	"ba1d76fd": dict(rule="FT-12/jp", fix="patch"),  # Japan's narrower window
	"9646aa3f": dict(rule="AW-6", fix="sturdy"),  # the game's first task
	"9646aa3f/2": dict(fix="patch"),  # a pointer check on the scene word
	"fca543e0": dict(rule="GS-7/de", fix="patch"),  # Germany's addresses
	"fca543e0/2": dict(rule="GS-1", fix="patch"),  # 0xFF passed over
	"fca543e0/3": dict(rule="SMA-1/jp", fix="patch"),  # Japan's address
	"a5887836": dict(rule="FT-14", fix="sturdy"),  # the place's menu closed by the hidden copy
	"d385d56c": dict(rule="GS-7", fix="sturdy"),  # the battle menu byte that holds on every turn
	"ef178e2c": dict(rule="GS-1", fix="sturdy"),  # the field menu's own byte
	"bc0c3d4c": dict(rule="SMA-3", fix="patch"),  # the HUD's rows
	"c2e66fd2": dict(rule="FT-7", fix="sturdy"),  # a scene flag set in every closing scene
	"3fa3fbe9": dict(rule="FT-7", fix="sturdy"),  # another won-battle marker
	"12f6e545": dict(rule="PP-1", fix="sturdy"),  # the game never changed
	"dc94ccb3": dict(fix="patch"),  # the logo taken again
	"ee0faca7": dict(rule="AW2-1", fix="patch"),  # the DAMAGE box's sprites moved
	"ab4419cb": dict(rule="AW-7", fix="sturdy"),  # conversations found by what they are
	"e7c6cb90": dict(rule="FE-7", fix="patch"),  # an off-map probe
	"c9048a96": dict(rule="FE-9", fix="patch"),  # one more portrait palette
	"9c9704db": dict(rule="NTR-2", fix="sturdy"),  # the fly-over's timer (200, a frame before the HUD's, exact on every start tried), not the label alone
	"9c9704db/2": dict(rule="NTR-4", fix="sturdy"),  # told by the HUD coming on, not by a flag that stays set
	"9c9704db/3": dict(rule="NTR-7", fix="patch"),  # the other release's address for the same byte; cases now finish a Cup, Race for Fun and Time Trial in Europe
	"9c9704db/4": dict(rule="NTR-6", fix="patch"),  # the box widened to the widest language (48-192), checked in all five European languages
	"9c9704db/5": dict(rule="NTR-10", fix="sturdy"),  # told by the pause, not by the game's HUD: the picture goes with the state (hud.statePic), checked in both releases and across courses
	"9c9704db/6": dict(rule="NTR-11", fix="sturdy"),  # told by the kind of jump: a rewind stays in the race and keeps its scenery, only a load takes it again
	"1e12120e": dict(fix="patch"),  # more sprite rules
	"9008cf9d": dict(fix="sturdy"),  # the game's processes looked up by script
	"ab5acfe5": dict(rule="AW-1", fix="patch"),  # the digit rule narrowed
	"f7e8b9eb": dict(rule="AW-1", fix="patch"),  # the tile range widened
	"f7e8b9eb/2": dict(rule="AW-1", fix="sturdy"),  # a piece latched by size and place, not stillness
	"e1d05877": dict(rule="AW-1", fix="patch"),  # the info's rows
	"5753802a": dict(rule="AW-1", fix="sturdy"),  # pieces marked stale on a load
	"a9dd5914": dict(rule="AW-1", fix="patch"),  # the rain's sprites left out
	"3cf64323": dict(rule="SMA-2", fix="patch"),  # a second set of probes
	"0645ffc0": dict(rule="SMA-2", fix="patch"),  # the priority bits masked
	"173c536d": dict(rule="TH3-1", fix="patch"),  # the hide rows widened
	"80128bfd": dict(rule="SMA-4", fix="patch"),  # the mode range widened
	"83406d54": dict(fix="patch"),  # a tile range left out
	"95adcdb3": dict(fix="patch"),  # the display check loosened
	"477c4c63": dict(rule="SMA-6", fix="sturdy"),  # the game's mode
	"c80db06a": dict(rule="TH2-4", fix="sturdy"),  # the HUD's own sprites, not a VRAM count
	"a32158a1": dict(rule="MZM-4", fix="sturdy"),  # dimming off
	"9c37125d": dict(rule="LTTP-2", fix="patch"),  # real content needed
	"6d5a98a7": dict(rule="LTTP-1", fix="sturdy"),  # waits for the game's normal play
	"0d770d01": dict(rule="SPP-2", fix="sturdy"),  # kept states dropped on a load
	"0d770d01/2": dict(rule="SPP-2", fix="patch"),  # no sprites placed in the intro
	"5b9e16b0": dict(rule="SPP-2", fix="sturdy"),  # only the vertical scroll carried
	"b1c46146": dict(rule="SPP-2", fix="patch"),  # a mid-frame copy gets its own sprite table back
	"a37795d6": dict(rule="SPP-2", fix="patch"),  # long frames handled
	"608d9f35": dict(rule="WWI-15", fix="patch"),  # onCold's second probe takes BG1 or BG2 up, not BG1 alone
	"f236591d": dict(rule="WWI-15", fix="patch"),  # onCold's first probe takes BG1CNT 0x1D09 or 0x1D03
	"6f84e216": dict(rule="EON-2", fix="sturdy"),  # the game's level pointer and who plays
	"6f84e216/2": dict(rule="EON-5", fix="patch"),  # screen 0x11 only with who == 2
	"6f84e216/3": dict(rule="EON-4", fix="patch"),  # the hidden copy's START timing
	"91f3b37b": dict(rule="EON-2", fix="sturdy"),  # the rope told apart by size
	"1509c959": dict(rule="MP-1", fix="sturdy"),  # the clear pixels black (logo.clearBlack)
	"1509c959/2": dict(rule="MP-3", fix="sturdy"),  # the pause box's own sprite keeps the HUD on, its picture held
	"1509c959/3": dict(rule="MP-6", fix="sturdy"),  # the split stays on through the pause
	"1509c959/4": dict(rule="MP-3", fix="sturdy"),  # the HUD's own palette says the fade: its picture held
	"6ceef940": dict(rule="MP-6", fix="sturdy"),  # each HUD piece by its exact place and shape
	"b6975f73": dict(rule="MP-3", fix="sturdy"),  # the flash pieces by their exact place and shape
	"c558162c": dict(rule="DMS-4", fix="sturdy"),  # the game's own turn byte
	"c558162c/2": dict(rule="DMS-2", fix="patch"),  # DISPCNT's mode and BG3 bits added to the list's signature
	"68476e1d": dict(rule="DMS-3", fix="sturdy"),  # the duel told by its screen
	"313d9693": dict(rule="DMS-1", fix="sturdy"),  # read only while the bar is up (BG1VOFS bit 8)
	"4fbaeaa3": dict(rule="KKK-7", fix="patch"),  # the HUD kept on through those frames (stay)
	"8bf89480": dict(rule="DBA-7", fix="sturdy"),  # the stage's own hold byte (pause, collectibles screen, down)
	"ac9c9c6c": dict(rule="DBA-5", fix="sturdy"),  # all of BG0 below the health bar back on the game screen, the boss bar's box to its own rows
	"b469ffcf": dict(rule="DBA-13", fix="sturdy"),  # the other layer's picture down as soon as the piece layout is back, whatever came between
	"edd6c81a": dict(rule="RGA-4", fix="patch"),  # the weapon's box left on the second screen
	"b02b1377": dict(rule="LOTR-8", fix="sturdy"),  # the game's own level object instead of the mode byte alone
	"2eff2558": dict(rule="LOTR-10", fix="patch"),  # START retried, no backoff
	"ecdc0f7c": dict(rule="LOTR-1", fix="sturdy"),  # any mode but the known non-play ones; stats settle on their still column
	"ff48c5c1": dict(rule="CBP-2", fix="sturdy"),  # the game's mode byte, the same values in every release
	"5aa6409e": dict(rule="CBP-4", fix="patch"),  # a rule per piece, in its own place
	"9317d087": dict(rule="CBP-3", fix="sturdy"),  # a 3:2 picture (320x212)
	"9317d087/2": dict(rule="CBP-4", fix="patch"),  # the crystal's column to row 28; the HUD's shapes only
	"afd7424b": dict(rule="CBP-4", fix="sturdy"),  # the game's own mode byte (free, talking, paused)
	"afd7424b/2": dict(rule="CBP-3", fix="patch"),  # whole, still, opaque, colours held, checked again on the frame drawn
	"49196990": dict(rule="CHA-3", fix="patch"),  # the choices' box down to row 140
	"6a9943f7": dict(rule="CB2-3", fix="patch"),  # the choices' box down to row 140
	"7e905a28": dict(rule="CB2-3", fix="sturdy"),  # the IWRAM part loaded for every level, not one engine's pointer
	"7f3bd398": dict(rule="CB2-4", fix="sturdy"),  # the pages turned until the game comes back to the first, not counted from +8
	"1fd2791c": dict(rule="CHA-3", fix="sturdy"),  # the game's part word decides, as N-Tranced's C2_PART
	"478f4f4d": dict(rule="AR-4", fix="sturdy"),  # the HUD told from Spyro by priority, any shape; all three pieces in place before a capture
	"a70bbff9": dict(rule="S2-4", fix="patch"),  # the gem's box from x -48
	"1baef438": dict(rule="SOI-11", fix="sturdy"),  # the Sparx level's own object, not the places' camera
	"43fff665": dict(rule="SOI-11", fix="sturdy"),  # the level data's pointers and the layers' size, not the object's changing fields
	"1c625f3a": dict(rule="S2-6", fix="patch"),  # play's second value (1) added; other values unknown
	"65f80fa0": dict(rule="S2-6", fix="sturdy"),  # the ROM put back after every map
	"5f05f17f": dict(rule="AR-7", fix="patch"),  # Europe's ice value still unseen
	"16ca836c": dict(rule="GG-2", fix="sturdy"),  # by palette, size and place, never by tile
	"edfc4c97": dict(rule="GG-2", fix="sturdy"),  # the page by its place in the bar's row
	"bc22f40c": dict(rule="JGR-2", fix="patch"),  # the palette rule narrowed to the commands' rows
	"381c52d1": dict(rule="JGR-2", fix="sturdy"),  # layers plus the HUD meter / RESUME sprite
	"e2248629": dict(rule="GXDA-2", fix="sturdy"),  # the PDA's Edit Deck by its registers
	"a411337e": dict(rule="GXDA-9", fix="patch"),  # one more register combination
	"ed30658f": dict(rule="GXDA-2", fix="sturdy"),  # by the layers Deck Edit shows, not the one that is off
	"f2dfd746": dict(rule="GSH-4", fix="sturdy"),  # the game's own scene handler, not the mode byte alone
	"b4d5db04": dict(rule="GSH-2", fix="sturdy"),  # the rows above drawn from the layer as the game sets it up below the HUD
	"d6c526c1": dict(rule="GSH-2", fix="sturdy"),  # the HUD's old rows: only the continued scenery
	"91caadbd": dict(rule="GSH-2", fix="sturdy"),  # a black bar, the split on all through a stage
	"aa6c4856": dict(rule="GSH-2", fix="sturdy"),  # with the text box's own flag
	"139fa2d5": dict(rule="GSH-4", fix="patch"),  # a 0 after a 10 held, by the last mode kept
	"c9d6c1af": dict(rule="GSH-2", fix="sturdy"),  # the conversation's own BG1 setup
	"7dcbd066": dict(rule="ST2-5", fix="sturdy"),  # the HUD's own face sprite as well
	"7dcbd066/2": dict(rule="MPL-2", fix="sturdy"),  # compared place by place
	"7dcbd066/3": dict(rule="MVDK-4", fix="patch"),  # its shape (16x32) left out
	"7dcbd066/4": dict(rule="NFO-2", fix="patch"),  # one more sprite rule
	"7dcbd066/5": dict(rule="ST3-2", fix="sturdy"),  # the rows with anything on them found in the picture
	"7dcbd066/6": dict(rule="SMA-2", fix="patch"),  # not taken unless it reaches across
	"7d5332f9": dict(rule="ST2-4", fix="sturdy"),  # BG0CNT as well
	"7d5332f9/2": dict(rule="ST3-5", fix="sturdy"),  # the game's own sprite list, a frame ahead
	"7d5332f9/3": dict(rule="MPL-2", fix="sturdy"),  # dark without it, then lit
	"7d5332f9/4": dict(rule="SM4-2", fix="patch"),  # not from a wipe till they've been gone
	"7d5332f9/5": dict(rule="STF-5", fix="sturdy"),  # never behind a closed wipe
	"7d5332f9/6": dict(rule="SMA-2", fix="sturdy"),  # by the block's first row
	"1249c778": dict(rule="SMA-2", fix="sturdy"),  # the row under it
	"1249c778/2": dict(rule="SMA-2", fix="sturdy"),  # sprites over a backdrop darkened to black
	"1249c778/3": dict(rule="SMA-2", fix="sturdy"),  # hud.stayOr
	"58f5aa41": dict(rule="PPG-3", fix="sturdy"),  # the game's own screen state, not the picture
	"6111db75": dict(rule="MZM-5", fix="sturdy"),  # the game's own mode byte
	"6111db75/2": dict(rule="MF-5", fix="sturdy"),  # the same, by release
	"521f754a": dict(rule="MF-6", fix="sturdy"),  # only states the map was captured from
	"b8538b3b": dict(rule="GZD-3", fix="sturdy"),  # the block read from the register, not one value of it
	"b8538b3b/2": dict(rule="GZD-8", fix="sturdy"),  # what the slot holds, and the bar the game draws
	"1ad305ba": dict(rule="NFO-2", fix="sturdy"),  # the kanji's own layer setting, as the HUD's other form
	"1ad305ba/2": dict(rule="NFO-3", fix="sturdy"),  # the HUD's own palettes and sizes
	"1ad305ba/3": dict(rule="CB2-2", fix="sturdy"),  # the display mode only SAVE GAME uses there
	"1ad305ba/4": dict(rule="CB2-7", fix="sturdy"),  # the page's best moment, whatever the faces do
	"1ad305ba/5": dict(rule="AW2-1", fix="sturdy"),  # measured against the text and the panel, for any map
	"1ad305ba/6": dict(rule="WWI-2", fix="patch"),  # the stage's count added
	"49991711": dict(rule="AW2-1", fix="sturdy"),  # the solid block alone
	"098f8435": dict(rule="MZM-6", fix="sturdy"),  # the page looked at again once the pause is up
	"4907ba61": dict(rule="MF-5", fix="patch"),  # the ending's modes added
	"4907ba61/2": dict(rule="MZM-5", fix="patch"),  # the same
	"8c4a0fe6": dict(rule="DBA-14", fix="sturdy"),  # the fade's own registers, step for step
	"f22e9d1e": dict(rule="STF-5", fix="sturdy"),  # the HUD's own sprites as well
	"ac936b15": dict(rule="DBA-9", fix="sturdy"),  # the stage's own layers as well, checked over a whole run and the talks it skips
	"4ff90ac2": dict(rule="DBA-2", fix="sturdy"),  # pressed until taken, the last picture kept
	"4ff90ac2/2": dict(rule="DBA-12", fix="sturdy"),  # left out by what the move is
	"4ff90ac2/3": dict(rule="DBA-9", fix="sturdy"),  # the display's own setup there
	"4ff90ac2/4": dict(rule="DBA-14", fix="sturdy"),  # the palette read as well
	"2944657f": dict(rule="AW2-6", fix="patch"),  # a second longer
	"2944657f/2": dict(rule="KKR-1", fix="patch"),  # a second longer
	"2944657f/3": dict(rule="BOF-1", fix="patch"),  # two seconds longer
	"2944657f/4": dict(rule="SOM-4", fix="patch"),  # the limit lower
	"2944657f/5": dict(rule="YWC-7", fix="patch"),  # the limit lower
	"95dec8b4": dict(rule="CVC-5", fix="sturdy"),  # only 000000 clear
	"95dec8b4/2": dict(rule="GS-5", fix="sturdy"),  # closed-in black solid; Japan: only 000000 clear
	"95dec8b4/3": dict(rule="CB2-1", fix="sturdy"),  # closed-in black solid
	"95dec8b4/4": dict(rule="RCR-1", fix="sturdy"),  # closed-in black of 100 pixels or more solid
	"26bd791f": dict(rule="FE-1", fix="sturdy"),  # the sprites hidden, no limit
	"26bd791f/2": dict(rule="HM-5", fix="sturdy"),  # the sprites hidden, no limit
	"26bd791f/3": dict(rule="MFM-5", fix="sturdy"),  # the sprites hidden, no limit
	"26bd791f/4": dict(rule="MMBN6-1", fix="sturdy"),  # the sprites hidden, no limit
	"5b0be026": dict(rule="TH2-3", fix="sturdy"),  # the mask measured on the title
	"5b0be026/2": dict(rule="TSB-1", fix="sturdy"),  # the mask measured on the title
	"5b0be026/3": dict(rule="DBZ-1", fix="sturdy"),  # the mask measured on the title
	"b28800cc": dict(rule="ER-5", fix="sturdy"),  # held until the arrows are gone and the bars all drawn
	"bde74aef": dict(rule="FV-4", fix="sturdy"),  # the last map kept while the menu opens
	"ae80108c": dict(rule="FF6-10", fix="sturdy"),  # waits for the palette's fade
	"e96cb55b": dict(rule="WL4-9", fix="sturdy"),  # its sprites told by their tiles, wherever they are
	"93a4651e": dict(rule="CNK-3", fix="patch"),  # the lowest rows by the HUD's palette
	"798c85d4": dict(rule="SA3-4", fix="sturdy"),  # the new place's own picture waited for
	"3e243839": dict(rule="MPT-1", fix="sturdy"),  # the mask measured on the title
	"3e243839/2": dict(rule="MGA-1", fix="sturdy"),  # the mask measured on the title
	"3e243839/3": dict(rule="MPM-1", fix="sturdy"),  # the mask measured on the title
	"3e243839/4": dict(rule="RGA-1", fix="sturdy"),  # the mask measured on the title
	"fa14e7e0": dict(rule="MMBN2-1", fix="sturdy"),  # the mask measured on the title
	"fa14e7e0/2": dict(rule="MRA-1", fix="sturdy"),  # the mask measured on the title
	"fa14e7e0/3": dict(rule="CBJ-1", fix="sturdy"),  # the mask measured on the title
	"fa14e7e0/4": dict(rule="DK-1", fix="sturdy"),  # the mask measured on the title
	"fa14e7e0/5": dict(rule="CNK-1", fix="sturdy"),  # the mask measured on the title
	"d2325861": dict(rule="BOF-1", fix="sturdy"),  # the logo's own layers and limit
	"d2325861/2": dict(rule="MMBN3-1", fix="sturdy"),  # the mask measured on the title
	"d2325861/3": dict(rule="BK-1", fix="sturdy"),  # a limit below the logo
	"d2325861/4": dict(rule="DBZ2-1", fix="sturdy"),  # the mask measured on the title
	"d2325861/5": dict(rule="RSD-4", fix="sturdy"),  # the mask measured on the title
	"d2325861/6": dict(rule="YSC-5", fix="sturdy"),  # the mask measured on the title
	"bb8e87bf": dict(rule="SMA-4", fix="sturdy"),
	"bb8e87bf/2": dict(rule="SMA-2", fix="sturdy"),
	"bb8e87bf/3": dict(rule="SMA-3", fix="sturdy"),
	"bb8e87bf/4": dict(rule="SMA-8", fix="sturdy"),
	"bb8e87bf/5": dict(rule="SM4-2", fix="sturdy"),
	"bb8e87bf/6": dict(rule="SM4-12", fix="sturdy"),
	"bb8e87bf/7": dict(rule="M3-11", fix="sturdy"),
	"bb8e87bf/8": dict(rule="M3-3", fix="sturdy"),
	"b320aed9": dict(rule="M3-10", fix="patch"),  # a time limit: nothing in the game tells these scenes from a conversation
	"bb8e87bf/9": dict(rule="TMC-9", fix="sturdy"),
	"bb8e87bf/10": dict(rule="WWI-3", fix="sturdy"),
	"bb8e87bf/11": dict(rule="WWI-11", fix="sturdy"),
	"a5baab78": dict(rule="SMA-4", fix="sturdy"),
	"b38d2a37": dict(rule="SR-1", fix="sturdy"),  # the mask measured on the title
	"b38d2a37/2": dict(rule="GT3-1", fix="patch"),  # the mask measured on the title
	"b38d2a37/3": dict(rule="TJ-1", fix="patch"),  # the mask measured on the title
	"b38d2a37/4": dict(rule="SA2-1", fix="sturdy"),  # the mask measured on the title
	"b38d2a37/5": dict(rule="FF-1", fix="sturdy"),  # an even rim
	"b38d2a37/6": dict(rule="FE-1", fix="sturdy"),  # its layer left out
	"b38d2a37/7": dict(rule="FE6-1", fix="sturdy"),  # its layer left out
	"5acae14f": dict(rule="TJ-1", fix="sturdy"),  # an even outline drawn
	"5acae14f/2": dict(rule="GT3-1", fix="patch"),  # that gap left out of the mask
	"ce23c356": dict(rule="PK-1", fix="sturdy"),  # the edge's shades left out
	"ce23c356/2": dict(rule="MMBN4-1", fix="patch"),  # the edge's shades left out
	"ce23c356/3": dict(rule="MB-1", fix="sturdy"),  # the edge's shades left out
	"ce23c356/4": dict(rule="MPL-1", fix="sturdy"),  # the edge's shades left out
	"a7951651": dict(rule="MMBN4-1", fix="sturdy"),  # down to the solid black
	"ad47d600": dict(rule="JGR-1", fix="sturdy"),  # measured on the title
	"ad47d600/2": dict(rule="GZD-1", fix="sturdy"),  # measured on the title
	"ad47d600/3": dict(rule="WL4-1", fix="sturdy"),  # measured on the title
	"ad47d600/4": dict(rule="TH3-2", fix="sturdy"),  # measured on the title
	"756087e8": dict(rule="DKKS-1", fix="sturdy"),  # a lower limit
	"756087e8/2": dict(rule="LS-1", fix="sturdy"),  # a lower limit
	"756087e8/3": dict(rule="SLM-1", fix="sturdy"),  # a lower limit
	"756087e8/4": dict(rule="DMK-5", fix="sturdy"),  # the limit moved, the shades cleared
	"756087e8/5": dict(rule="GSH-1", fix="patch"),  # another frame, the sides trimmed
	"756087e8/6": dict(rule="GS2-5", fix="patch"),  # by shade, with limits
	"756087e8/7": dict(rule="RSP-1", fix="sturdy"),  # measured from the lettering
	"756087e8/8": dict(rule="GT1-1", fix="patch"),  # that gap left out of the mask
	"756087e8/9": dict(rule="BGD-6", fix="sturdy"),  # the edge's shades left out
	"756087e8/10": dict(rule="ER-7", fix="sturdy"),  # the edge's shades left out
	"756087e8/11": dict(rule="M3-1", fix="sturdy"),  # a mask of its own
	"756087e8/12": dict(rule="PMD-1", fix="sturdy"),  # a white edge drawn
	"9b71ec92": dict(rule="LS-1", fix="sturdy"),  # a mask of its own, one even edge
	"5ada0f35": dict(rule="DBZ-3", fix="sturdy"),  # by place, size and priority
	"5ada0f35/2": dict(rule="DBZ-3", fix="patch"),  # held while the palette is black
	"5ada0f35/3": dict(rule="DBZ-1", fix="patch"),  # the credits' own screen setup
	"5ada0f35/4": dict(rule="RCR-2", fix="sturdy"),  # live, not from the capture
	"45b3ed72": dict(rule="DBZ-5", fix="sturdy"),  # by the counter's own box on BG0
	"fe190a9b": dict(rule="AW2-6", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/2": dict(rule="ST3-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/3": dict(rule="DMS-4", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/4": dict(rule="FE-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/5": dict(rule="FE6-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/6": dict(rule="GBW-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/7": dict(rule="GT3-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/8": dict(rule="GT1-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/9": dict(rule="MFM-5", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/10": dict(rule="MK-6", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/11": dict(rule="MPT-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/12": dict(rule="MVDK-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/13": dict(rule="MB-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/14": dict(rule="MMBN-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/15": dict(rule="MMBN4-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/16": dict(rule="MMBN6-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/17": dict(rule="SA-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/18": dict(rule="SA3-1", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/19": dict(rule="SMB2-6", fix="sturdy"),  # logo.stray, down to the outline
	"fe190a9b/20": dict(rule="WWI-1", fix="sturdy"),  # logo.stray, down to the outline
	"c3de5c43": dict(rule="ST3-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/2": dict(rule="GT3-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/3": dict(rule="GT1-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/4": dict(rule="MFM-5", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/5": dict(rule="MK-6", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/6": dict(rule="MPT-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/7": dict(rule="MVDK-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/8": dict(rule="MB-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/9": dict(rule="MMBN-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/10": dict(rule="MMBN4-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/11": dict(rule="MMBN6-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/12": dict(rule="SA-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/13": dict(rule="SA3-1", fix="sturdy"),  # the pixels softened (stray_soften)
	"c3de5c43/14": dict(rule="SMB2-6", fix="sturdy"),  # the pixels softened (stray_soften)
	"092ffaa7": dict(rule="MFM-5", fix="sturdy"),  # logo.fillHoles
	"092ffaa7/2": dict(rule="SMB2-6", fix="patch"),  # more colours on its list
	"4e16125c": dict(rule="SRTOG-1", fix="sturdy"),  # the whole ring measured on the title
	"4e16125c/2": dict(rule="SRTOG-1", fix="sturdy"),  # the edge's shades left out
	"1b1084c4": dict(rule="SRTOG2-10", fix="sturdy"),  # the aiming test dropped for the bars' shape
	"1b1084c4/2": dict(rule="SRTOG2-10", fix="sturdy"),  # the rested-frames count, a frame ahead
	"3bf2a2ab": dict(rule="MMZ-7", fix="sturdy"),  # the picture behind the bar has the game's sprites in it
	"43ab2aa9": dict(rule="MMZ-2", fix="sturdy"),  # every length the game has, measured
	"43ab2aa9/2": dict(rule="MMZ-7/slow", fix="sturdy"),  # the screen's own map too
	"43ab2aa9/3": dict(rule="MMZ-4", fix="sturdy"),  # Zero not there yet, the game's own state
	"97bc5718": dict(rule="BT-5", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/2": dict(rule="CBJ-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/3": dict(rule="CVA-4", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/4": dict(rule="CB2-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/5": dict(rule="CNK-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/6": dict(rule="DK-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/7": dict(rule="STF-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/8": dict(rule="FT-7", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/9": dict(rule="GG-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/10": dict(rule="MDG-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/11": dict(rule="ML-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/12": dict(rule="MGA-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/13": dict(rule="MPL-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/14": dict(rule="MMBN3-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/15": dict(rule="MMBN6-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/16": dict(rule="MRA-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/17": dict(rule="SPP-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/18": dict(rule="AR-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/19": dict(rule="WL4-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/20": dict(rule="WWT-1", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/21": dict(rule="GXDA-6", fix="patch"),  # logo.stray, down to the outline
	"97bc5718/22": dict(rule="RSD-4", fix="patch"),  # logo.stray, down to the outline
	"d5c030f1": dict(rule="BT-5", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/2": dict(rule="CBJ-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/3": dict(rule="CVA-4", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/4": dict(rule="CB2-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/5": dict(rule="CNK-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/6": dict(rule="DK-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/7": dict(rule="STF-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/8": dict(rule="FT-7", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/9": dict(rule="GG-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/10": dict(rule="MDG-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/11": dict(rule="ML-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/12": dict(rule="MGA-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/13": dict(rule="MPL-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/14": dict(rule="MMBN3-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/15": dict(rule="MMBN6-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/16": dict(rule="MRA-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/17": dict(rule="SPP-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/18": dict(rule="AR-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/19": dict(rule="WL4-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/20": dict(rule="WWT-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/21": dict(rule="GXDA-6", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/22": dict(rule="RSD-4", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/23": dict(rule="YSC-4", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/24": dict(rule="CRV-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/25": dict(rule="CRGX-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/26": dict(rule="GT3-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/27": dict(rule="GT2-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/28": dict(rule="MP-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/29": dict(rule="MPM-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/30": dict(rule="PP-4", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/31": dict(rule="RCR-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/32": dict(rule="TOP-4", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/33": dict(rule="TMC-9", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/34": dict(rule="GT1-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/35": dict(rule="MPT-1", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"d5c030f1/36": dict(rule="HPA-6", fix="sturdy"),  # cut out by hand (tools/logo_art.py)
	"33663582": dict(rule="CVA-4", fix="sturdy"),
	"33663582/2": dict(rule="PP-4", fix="sturdy"),
	"e79cc395": dict(rule="SA3-3", fix="patch"),  # the layers that vary left out of the probe
	"e79cc395/2": dict(rule="SA3-3/key", fix="sturdy"),  # by the time's label
	"e79cc395/3": dict(rule="CHA-2", fix="sturdy"),  # logoIfOr, every frame
	"e79cc395/4": dict(rule="CHA-6", fix="sturdy"),  # held from the pause to the next place
	"e79cc395/5": dict(rule="CB2-2", fix="sturdy"),  # logoIfOr, every frame
	"e79cc395/6": dict(rule="CB2-6", fix="sturdy"),  # held from the pause to the next place
	"e79cc395/7": dict(rule="SMBJ-3", fix="sturdy"),  # the top HUD's own sprite says play
	"ed23ec8f": dict(rule="RCR-6", fix="sturdy"),  # black for as long as the game's own picture is
	"b0e64b70": dict(rule="SA-3", fix="sturdy"),
	"b0e64b70/2": dict(rule="SA-2", fix="sturdy"),
	"b0e64b70/3": dict(rule="SA-2", fix="sturdy"),
	"b0e64b70/4": dict(rule="SA-3", fix="sturdy"),
	"b0e64b70/5": dict(rule="CVH-4", fix="sturdy"),
	"b0e64b70/6": dict(rule="CVC-5", fix="sturdy"),
	"b0e64b70/7": dict(rule="CVA-4", fix="sturdy"),
	"ba68f2de": dict(rule="CVC-5", fix="sturdy"),
	"ba68f2de/2": dict(rule="CVH-4", fix="sturdy"),
	"7a8a64e3": dict(rule="CVA-4", fix="sturdy"),
	"d818f0e0": dict(rule="BF-1", fix="sturdy"),
	"d818f0e0/2": dict(rule="BF-4", fix="sturdy"),
	"d818f0e0/3": dict(rule="BF-5", fix="sturdy"),
	"d818f0e0/4": dict(rule="BF-4", fix="sturdy"),
	"53c98a6b": dict(rule="BF-4", fix="sturdy"),
	"b0d0f2b4": dict(rule="DBZ2-9", fix="sturdy"),
	"b0d0f2b4/2": dict(rule="DBZ2-1", fix="sturdy"),
	"b0d0f2b4/3": dict(rule="DBZ2-5", fix="sturdy"),
	"b0d0f2b4/4": dict(rule="BF-9", fix="sturdy"),
	"4cea0f3d": dict(rule="DBZ2-3", fix="sturdy"),
	"4cea0f3d/2": dict(rule="BF-2", fix="sturdy"),
	"4cea0f3d/3": dict(rule="DBZ2-3", fix="sturdy"),
	"4cea0f3d/4": dict(rule="DBZ2-9", fix="sturdy"),
	"78109018": dict(rule="GS2-1", fix="sturdy"),
	"563c5bf0": dict(rule="SM3-1", fix="sturdy"),
	"563c5bf0/2": dict(rule="SM3-3", fix="sturdy"),
	"563c5bf0/3": dict(rule="ML-3", fix="sturdy"),
	"563c5bf0/4": dict(rule="ML-3", fix="sturdy"),
	"563c5bf0/5": dict(rule="ML-1", fix="sturdy"),
	"563c5bf0/6": dict(rule="GS-1", fix="sturdy"),
	"563c5bf0/7": dict(rule="GS-4", fix="patch"),
	"563c5bf0/8": dict(rule="GS-8", fix="sturdy"),
	"563c5bf0/9": dict(rule="GS-7", fix="sturdy"),
	"563c5bf0/10": dict(rule="GS-7", fix="sturdy"),
	"563c5bf0/11": dict(rule="GS2-7", fix="sturdy"),
	"f5b49866": dict(rule="SMBJ-1", fix="sturdy"),  # taken again from the loading, the button left out
	"d61d647d": dict(rule="EVS-7", fix="sturdy"),  # every state the game draws its HUD in, from its own code
	"45f72b5b": dict(rule="BES-3", fix="sturdy"),  # its place and priority
	"651130c2": dict(rule="NF-7", fix="sturdy"),  # hud.fadeWhole, and logoIf at once in the black
	"651130c2/2": dict(rule="NF-2", fix="sturdy"),  # the page that is up alone, checked on every frame of a session
	"3a3a9287": dict(rule="DOOM2-2", fix="sturdy"),  # what draws the screen, by every way in
	"40f29d81": dict(rule="NF-4", fix="patch"),  # replaced by 651130c2/2
	"cf84558b": dict(rule="DNA-8", fix="sturdy"),  # the routine that marks those columns switched off
	"f20bcead": dict(rule="DOOM-2", fix="sturdy"),  # the game's own message word cleared before the map is taken
	"f20bcead/2": dict(rule="DOOM-8", fix="sturdy"),  # the copy's own flags as its view is finished
	"7350e1bb": dict(rule="DOOM2-8", fix="sturdy"),  # turns counted from the lowered horizon on
	"8f924e57": dict(rule="DOOM-7", fix="sturdy"),  # every weapon combination checked against what moving presses, for every game
	"8a930809": dict(rule="DOOM2-6", fix="sturdy"),  # the same
	"b9ded35d": dict(rule="SBD-1", fix="patch"),  # 1 taken as free too
	"e1632c6b": dict(rule="SSC-1", fix="patch"),  # 1 taken as free too
	"e1632c6b/2": dict(rule="SSC-10", fix="sturdy"),  # the menu's own flag for a Map page
	"6e6b8f5f": dict(rule="SBD-3", fix="sturdy"),  # by the game's own byte for the line
	"116eefe0": dict(rule="TK-8", fix="sturdy"),  # the game screen itself read each frame
	"611f3a35": dict(rule="SSS-8", fix="sturdy"),  # by two palette entries the same in every place
	"611f3a35/2": dict(rule="SSS-7", fix="sturdy"),  # drawn again as the HUD goes off
	"c9b28e6b": dict(rule="SSS-8", fix="sturdy"),  # by the palette's brightest colour, step for step
	"c9b28e6b/2": dict(rule="SSS-9", fix="sturdy"),  # the HUD on all the time on foot, its picture held
	"d40e8cc7": dict(rule="YU-8", fix="sturdy"),  # read off the picture
	"f7c3dc47": dict(rule="YU-2", fix="sturdy"),  # forgotten with their pictures
	"eaeb23e8": dict(rule="RIV-1", fix="sturdy"),  # another screen of the game's, plain lettering on black
	"eaeb23e8/2": dict(rule="RIV-2", fix="sturdy"),  # by the game's own screen byte
	"503980bf": dict(rule="RIV-3", fix="sturdy"),  # forgotten with their pictures
	"503980bf/2": dict(rule="RIV-8", fix="sturdy"),  # by the screen byte, five frames before
	"bf6b9bb7": dict(rule="CIMA-4", fix="patch"),  # one more edge tile
	"0afc6066": dict(rule="CIMA-7", fix="sturdy"),  # by the menus' wallpaper going, 14 frames before
	"c5e7c3c7": dict(rule="RTS-4", fix="sturdy"),  # a row for every lap, the ranking lower
	"c5e7c3c7/2": dict(rule="RTS-6", fix="sturdy"),  # told by the results' own display setting
	"c5e7c3c7/3": dict(rule="RTS-9", fix="sturdy"),  # the whole frame's fade followed
	"caffce00": dict(rule="DR3-3", fix="sturdy"),  # hidden through black and the map too
	"caffce00/2": dict(rule="DR3-8", fix="sturdy"),  # by the crosshair's own size
	"311765cb": dict(rule="DR3-3", fix="sturdy"),  # to the screen's edge
	"da44b9ed": dict(rule="NSU-5", fix="sturdy"),  # the last clean race picture held till they are gone
	"531caf51": dict(rule="NSMW-5", fix="sturdy"),  # the last clean race picture held till they are gone
	"ea3017a2": dict(rule="SRR-3", fix="sturdy"),  # the pieces' own sprites only
	"ea3017a2/2": dict(rule="SRR-1", fix="sturdy"),  # the options menu's whole one, recoloured
	"4f4e76cf": dict(rule="SRR-3", fix="sturdy"),  # the box ends at the face
	"b3211995": dict(rule="SW-7", fix="sturdy"),
	"b3211995/2": dict(rule="SW-5", fix="sturdy"),
	"b3211995/3": dict(rule="SW-2", fix="sturdy"),
	"e17b0fff": dict(rule="ABOF-2", fix="patch"),
	"e17b0fff/2": dict(rule="ABOF-4", fix="sturdy"),
	"0da947ad": dict(rule="ABOF-2", fix="patch"),
	"d649fb9b": dict(rule="DDZ-2", fix="patch"),
	"d649fb9b/2": dict(rule="DDZ-6", fix="sturdy"),
	"bad38de0": dict(rule="GGB-6", fix="sturdy"),
	"0a8ab1e4": dict(rule="KEOD-4", fix="sturdy"),
	"3f76afcc": dict(rule="KEOD-7", fix="sturdy"),
	"1e0bab3c": dict(rule="KEOD-8", fix="sturdy"),  # emptied before each drawing
	"476918a9": dict(rule="LAS-4", fix="sturdy"),
	"e54fa647": dict(rule="LAS-2", fix="sturdy"),
	"fdb65322": dict(rule="LAS2-3", fix="sturdy"),
	"b2cc498f": dict(rule="LAS2-6", fix="sturdy"),
	"b2cc498f/2": dict(rule="LAS2-2", fix="sturdy"),  # the layers the map shows
	"acfe49f4": dict(rule="LAS2-2", fix="sturdy"),
	"3bb27636": dict(rule="TMNT-3", fix="sturdy"),
	"3bb27636/2": dict(rule="TMNT-4", fix="sturdy"),
	"676322ba": dict(rule="TMNT-3", fix="sturdy"),
	"676322ba/2": dict(rule="TMNT-3/points", fix="sturdy"),
	"5a136019": dict(rule="NSU2-5", fix="sturdy"),  # the last clean race picture held till they are gone
	"b2d9d61b": dict(rule="NSU2-4", fix="sturdy"),  # at the screen's top
	"6e6a199e": dict(rule="JPIA-3", fix="patch"),
	"77c17949": dict(rule="JPIA-3", fix="sturdy"),
	"4ddddaa3": dict(rule="JPIA-1", fix="sturdy"),
	"b61b9f6e": dict(rule="TGR-2", fix="patch"),  # the wraparound bit left out: every stage of the ten tracks checked
	"b61b9f6e/2": dict(rule="TGR-4", fix="patch"),  # 1st to 8th's sprites checked
	"b61b9f6e/3": dict(rule="TGR-4", fix="patch"),
	"aa23ec89": dict(rule="ACA-1", fix="patch"),  # the greys beside the white kept, the border drawn
	"48dcdaae": dict(rule="CBP-2", fix="sturdy"),
	"48dcdaae/2": dict(rule="CBP-8", fix="sturdy"),
	"48dcdaae/3": dict(rule="CBP-7", fix="sturdy"),
	"48dcdaae/4": dict(rule="MP-3/flash", fix="patch"),
	"48dcdaae/5": dict(rule="MP-3/fade", fix="sturdy"),
	"48dcdaae/6": dict(rule="WL4-9", fix="sturdy"),
	"48dcdaae/7": dict(rule="DNA-2", fix="sturdy"),
	"48dcdaae/8": dict(rule="DNA-5", fix="sturdy"),
	"d23b5b46": dict(rule="DNA-7", fix="patch"),
	"64d23205": dict(rule="SA2-2", fix="sturdy"),
	"64d23205/2": dict(rule="SA2-3", fix="sturdy"),
	"64d23205/3": dict(rule="SA2-9", fix="patch"),
	"64d23205/4": dict(rule="SA2-3/flash", fix="sturdy"),
	"64d23205/5": dict(rule="SOI-7", fix="sturdy"),
	"64d23205/6": dict(rule="SOI-11", fix="patch"),
	"ddcc372b": dict(rule="MMBN-6", fix="sturdy"),
	"ddcc372b/2": dict(rule="MMBN-1", fix="sturdy"),
	"29fd4957": dict(rule="DKKS-3", fix="sturdy"),
	"29fd4957/2": dict(rule="DKKS-3", fix="sturdy"),
	"29fd4957/3": dict(rule="BK-6", fix="sturdy"),
	"29fd4957/4": dict(rule="BK-4", fix="sturdy"),
	"29fd4957/5": dict(rule="MMBN2-6", fix="sturdy"),
	"29fd4957/6": dict(rule="MMBN2-6", fix="sturdy"),
	"7d0d3224": dict(rule="TCG-7/after", fix="sturdy"),
	"7d0d3224/2": dict(rule="TCG-7/turn", fix="sturdy"),
	"7d0d3224/3": dict(rule="TCG-1/received", fix="sturdy"),
	"8c43e77a": dict(rule="SHS2-3", fix="sturdy"),
}
