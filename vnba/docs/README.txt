DOLPHIN BLUE - RECOMP  (Made by Pocket_lucho with Claude)
========================================================

Static recompilation of Dolphin Blue (Sammy Atomiswave, 2003).
If you want to support me: https://buymeacoffee.com/pocket_lucho

INSTALLATION
1. Copy your dolphin.zip romset to the "roms" folder.
2. Copy the Atomiswave BIOS awbios.zip to the "data" folder (only needed the first time;
   not needed if your dolphin.zip already contains bios0.ic23).
3. Run BUILD_GAME.bat ONCE. It downloads the free llvm-mingw compiler (180 MB, first time
   only), generates the game code from YOUR ROM and compiles it into dblue_game.dll
   (3 to 15 minutes).
4. Run DolphinBlue-Recompiled.exe.

This package contains nothing from the game: no ROM, BIOS, graphics, sound or code.
dblue_game.dll and data\dblue_boot.state are generated from your files: do not share them.

OPTIONS (Tab key or the menu)
- Video: "Antialiasing (FXAA)", Internal resolution (supersampling), "Widescreen 16:9"
  (experimental: draws what lies outside 4:3).
- Cheats: infinite lives (player 1 and player 2).
- System > Advanced settings: button mapping, online play with GGPO (experimental; both
  players need the same build and the same romset).

TROUBLESHOOTING
- "Game code module not found": run BUILD_GAME.bat.
- After updating the .exe to a new version: run BUILD_GAME.bat again.
- Boot problems: delete data\dblue_boot.state (recreated with awbios.zip).

GPL v2 license (based on Flycast). Source code:
https://github.com/PocketLucho/Dolphin-Blue---Recomp

PHASE 2 PREVIEW (experimental): DolphinBlue-Native.exe is the project's own program, with the
same menus. It uses the same dblue_game.dll. A second gamepad is player 2. No online play or
button remapping yet.
