GBA DS libretro core for RetroArch
==================================

gba_ds_libretro.so plays GBA and Game Boy games in RetroArch with GBA DS's
second screen: the game's map, HUD or logo, as in the GBA DS app.

The full guide, with what each platform can show, is on the wiki:
https://github.com/kyannon/gba-ds/wiki/RetroArch-core

Install
-------
In RetroArch: Main Menu > Load Core > Install or Restore a Core, and pick
the .so file from this zip. Then load a game with the GBA DS core.

ROCKNIX: start games from EmulationStation, not from RetroArch's own Load
Content menu (it crashes on ROCKNIX with any core). To add the core to
EmulationStation's Game Boy Advance list, run over SSH:

    bash add-gba-ds-core.sh

then restart EmulationStation and choose retroarch / gba_ds as the game's
emulator and core. Delete /storage/.config/emulationstation/es_systems_gbadscore.cfg
to undo. On ROCKNIX both screens show on the top screen, one above the other:
its RetroArch can't put a game screen on the bottom one.

Core options
------------
Separate Screens: each screen in a view of its own where RetroArch can show
two (its newest builds). Off: the two screens in one frame, one above the
other.
