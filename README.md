# DOLPHIN BLUE - RECOMP

A static recompilation of **Dolphin Blue** (Sammy Atomiswave, 2003) for Windows and Linux.
Made by **Pocket_lucho** with Claude. [Leer en español](README.es.md)

The game's SH-4 machine code is translated ahead of time into C++ (one function per basic block)
and compiled to native code. The rest of the Atomiswave hardware (PowerVR2 graphics, AICA sound,
controls, encrypted cartridge) is provided by a fork of [Flycast](https://github.com/flyinghead/flycast).

This project reuses the framework of [Virtua NBA - Recomp](https://github.com/PocketLucho/Virtua-NBA---Recompilation)
(same author): recompiler, executor, BIOS-free boot, launcher and pause menu, builder and packaging. It is adapted
to the Atomiswave, a NAOMI derivative with half the main memory (16 MB instead of 32 MB), a 128 KB flash BIOS and
its own cartridge and input buses.

If you want to support me: https://buymeacoffee.com/pocket_lucho

## What you need

* Your own **Dolphin Blue** romset (`dolphin.zip`, MAME naming).
* The **Atomiswave BIOS** (`awbios.zip`) — only for the first start, to create a boot snapshot. Merged romsets
  that already contain `bios0.ic23` inside `dolphin.zip` also work. After the first start the game boots straight
  into its own code without the BIOS.
* Windows 10/11 x64, or Linux x86_64 (glibc 2.35+: SteamOS 3, Ubuntu 22.04 or newer, Fedora, Arch...).

**No game code, graphics, sound or BIOS is included in this repository or in the releases.**
The recompiled code is generated on your PC from your own ROM (see below).

## Getting started (Windows)

1. Download the release zip and extract it.
2. Copy `dolphin.zip` to `roms\` and `awbios.zip` to `data\`.
3. Run **`BUILD_GAME.bat`** (once). It
   * downloads the free [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) compiler (180 MB, first time only,
     checked by SHA-256),
   * runs the game up to its entry point and decodes its whole program into C++ (~55,000 blocks, a few seconds),
   * compiles it into `dblue_game.dll` (3–15 minutes depending on the CPU),
   * deletes the generated sources.
4. Run **`DolphinBlue-Recompiled.exe`**. Tab / the Settings menu opens the options.

## Getting started (Linux x86_64 / SteamOS)

Download `DolphinBlue-Recomp-linux-x64.tar.gz`, extract it, copy the ROM and BIOS as above, then run
`./build_game.sh` once and play with `./DolphinBlue.sh`. Nothing needs to be installed: if there is no C++
compiler (SteamOS), the builder downloads a portable one (Zig) into its own folder. On SteamOS do this in
Desktop Mode, then add `DolphinBlue.sh` to Steam as a non-Steam game. See `README-linux.txt` in the package.

## Features

* Native performance (recompiled code, no JIT), cycle-exact fallback for anything not precompiled. Checked against
  Flycast: identical CPU registers on every timeslice of a 3,600-frame play session (27.5 million timeslices).
* BIOS-free boot from a snapshot taken at the game's entry point (`0xAC010000`).
* Built-in cheats: infinite lives for player 1 and player 2.
* Own launcher and pause menu (same engine as Virtua NBA / Planet Harriers - Recomp, with an underwater look):
  pages Game, Video, Audio, Cheats and System, keyboard and gamepad navigation, Spanish and English. Flycast's
  full settings stay reachable from System > Advanced settings (button mapping, online play).
* FXAA antialiasing (DirectX 11 / OpenGL) on top of supersampling (internal resolution).
* Handhelds: the internal resolution has **Steam Deck** (800 lines) and **Legion Go S** (1200 lines, 1920x1200
  screen) presets that match their screen height exactly. On first start on a 1280x800 or 1920x1200 screen the
  matching one is picked and the game goes full screen (both can be changed in Video).
* Optional 16:9 (experimental): Flycast's widescreen rendering, geometry outside 4:3 is drawn instead of clipped.
* Per-pixel transparency sorting by default (water, smoke and explosion layers), with automatic fallback.
* Online play through Flycast's GGPO rollback netcode (experimental; both players need the same build and romset).

## Releases

Pushing a tag `v*` runs `.github/workflows/release.yml`, which builds both packages
(`vnba/tools/package_windows.sh`, `vnba/tools/package_linux.sh`) and publishes them as a GitHub release.

## Building from source

```bash
git clone --recursive https://github.com/PocketLucho/Dolphin-Blue---Recomp
cd Dolphin-Blue---Recomp
# Windows package (engine + builder), cross-compiled from Linux:
LLVM_MINGW=/path/to/llvm-mingw-20251104-ucrt-ubuntu-22.04-x86_64 vnba/tools/package_windows.sh
# Linux package (see the script header for the apt dependencies):
vnba/tools/package_linux.sh
```

The internal prefix `vnba` (folders, environment variables, symbols) comes from the Virtua NBA framework and was
kept on purpose; everything specific to this game and board is in [`core/game_config.h`](core/game_config.h).

Other targets:

* Libretro core for testing: `cmake -B build-lr -DLIBRETRO=ON && ninja -C build-lr`. The headless test frontend
  is `vnba/host/lr_headless.cpp`.
* Developer build with the blocks linked in (no DLL): generate the sources (`VNBA_GENERATE=<dir>`, see
  `vnba/builder/build_game.sh`) and configure with `-DVNBA_AOT_DIR=<dir>`.

Technical documentation: [vnba/docs/TECHNICAL.md](vnba/docs/TECHNICAL.md). Development log (Spanish):
[vnba/docs/STATUS.es.md](vnba/docs/STATUS.es.md).

## Phase 2 preview: DolphinBlue-Native

The packages also include `DolphinBlue-Native` (`.exe` on Windows), the project's own program: window,
OpenGL presentation (FXAA), audio, keyboard/gamepad, settings file (`dblue.ini`), save states, cheats and the
same menus. The Atomiswave board emulation is still Flycast's, loaded as a library (`dblue_core`), and is being
replaced piece by piece (the SH-4 interrupt controller, timers, DMA controller and the Atomiswave area-0 bus are
already the project's own, `core/vnba/board`). It uses the same `libdblue_game.so` / `dblue_game.dll` built by the
builder. A second gamepad is player 2. Not available yet in it: online play, button remapping, DirectX/Vulkan.
Keys: arrows, Z X C V (buttons 1-4), Enter (start), 5 (coin), Esc/Tab (menu), F11 (fullscreen).
Gamepad: A B X Y = buttons 1-4, Back = coin, Guide or Back+Start = menu.

## Legal

Menu fonts: Orbitron and Rajdhani, SIL Open Font License 1.1 (`core/ui/vnba/fonts`).

* This project is licensed under the **GNU GPL v2** (inherited from Flycast, see `LICENSE`).
  Flycast's original README is kept as [README.flycast.md](README.flycast.md).
* It contains **no copyrighted material from Sammy or Sega**: no ROM, BIOS, graphics, sounds, music or
  translated game code. Graphics, sound and music are always read at run time from the user's own ROM;
  the recompiled code (`dblue_game.dll` / `libdblue_game.so`) and the boot snapshot are generated locally from
  the user's files and **must not be redistributed**.
* `vnba/builder/dblue_seeds.txt` only lists addresses of code entry points, used to guide the decoder.
* "Dolphin Blue", "Sammy", "Atomiswave" and "SEGA" are trademarks of their owners; they are used only to describe
  what this software is compatible with. This project is not affiliated with or endorsed by them.
* This is not legal advice. Dumping your own cartridge is the only way to obtain the ROM legitimately.
