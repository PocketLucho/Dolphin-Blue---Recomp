DOLPHIN BLUE - RECOMP for Linux x86_64 and SteamOS  (Made by Pocket_lucho with Claude)
====================================================================================

If you want to support me: https://buymeacoffee.com/pocket_lucho

REQUIREMENTS: nothing to install. Works on SteamOS (Steam Deck, Legion Go S...), Ubuntu,
Fedora, Arch, etc. If the system has no C++ compiler, build_game.sh downloads a portable
one (Zig, ~45 MB) the first time, inside this folder. No sudo needed.
An internet connection is only needed the first time, and only if you have no g++.

INSTALLATION
1. Copy your dolphin.zip romset to the "roms" folder.
2. Copy the Atomiswave BIOS awbios.zip to the "data" folder (only needed the first time;
   not needed if your dolphin.zip already contains bios0.ic23).
3. Open a terminal in this folder and run ONCE:   ./build_game.sh
   It generates the game code from YOUR ROM and compiles it into libdblue_game.so.
4. To play run:   ./DolphinBlue.sh
   (if something fails, the reason is shown in a window and written to dblue.log)

STEAMOS (Steam Deck / Legion Go S)
1. Switch to Desktop Mode (Steam button > Power > Switch to Desktop).
2. Extract the .tar.gz (for example to ~/Games/DolphinBlue-Recomp) and copy the ROM and BIOS.
3. In the file manager (Dolphin), inside the folder: right click > "Open Terminal Here" and type:
       chmod +x build_game.sh DolphinBlue.sh DolphinBlue-Recompiled
       ./build_game.sh
4. Try the game with ./DolphinBlue.sh
5. To play in Game Mode: open Steam on the desktop > "Add a Game" > "Add a Non-Steam Game" >
   Browse > choose DolphinBlue.sh (set the filter to "All Files"). Back in Game Mode it shows
   up in your library. The gamepad works directly; the settings menu opens with the Tab key or
   with the button assigned in the controls options.
6. Resolution: on a Legion Go S (1920x1200) or a Steam Deck (1280x800) the game picks the
   internal resolution that matches the screen by itself (Legion Go S = 1200 lines,
   Steam Deck = 800) and starts full screen. Change it in Video > Internal resolution.

This package contains nothing from the game. libdblue_game.so and data/dblue_boot.state are
generated from your files: do not share them. GPL v2 license (based on Flycast).
Source code: https://github.com/PocketLucho/Dolphin-Blue---Recomp

PHASE 2 PREVIEW (experimental): ./DolphinBlue-Native is the project's own program, with the
same menus. It uses the same libdblue_game.so. A second gamepad is player 2. No online play or
button remapping yet.
