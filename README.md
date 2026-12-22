# DOLPHIN BLUE - RECOMP

A static recompilation of **Dolphin Blue** (Sammy Atomiswave, 2003) for Windows and Linux.
Made by **Pocket_lucho** with Claude. [Leer en español](README.es.md)

The game's SH-4 machine code is translated ahead of time into C++ (one function per basic block)
and compiled to native code. The rest of the Atomiswave hardware (PowerVR2 graphics, AICA sound,
controls, encrypted cartridge) comes from the common base shared with Virtua NBA, The House of the Dead 2 and
Virtua Tennis: [DC-PC-Base-comun](https://github.com/PocketLucho/DC-PC-Base-comun) (the `base/` submodule), which
now also emulates the Atomiswave: 16 MB of main memory, a 128 KB flash BIOS, the encrypted cartridge and the
Maple controllers.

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
   * runs the game up to its entry point and decodes its whole program into C++ (~76,000 blocks, a few seconds),
   * compiles it into `dblue_game.dll` (3–15 minutes depending on the CPU),
   * deletes the generated sources.
4. Run **`DolphinBlue-Recompiled.exe`**. Esc (or Back+Start on a gamepad) opens the menu.

## Getting started (Linux x86_64 / SteamOS)

Download `DolphinBlue-Recomp-linux-x64.tar.gz`, extract it, copy the ROM and BIOS as above, then run
`./build_game.sh` once and play with `./DolphinBlue.sh`. Nothing needs to be installed: if there is no C++
compiler (SteamOS), the builder downloads a portable one (Zig) into its own folder. On SteamOS do this in
Desktop Mode, then add `DolphinBlue.sh` to Steam as a non-Steam game. See `README-linux.txt` in the package.

## Features

* Native performance (recompiled code, no JIT), exact interpreter fallback for anything not precompiled.
* Boots without the BIOS after the first start (boot snapshot `data/dblue_boot_us.state`).
* OpenGL, Vulkan or **DirectX 11** (Windows). "Accurate transparency" off and **automatic quality** (lower
  internal resolution when a PC is too slow) for weak GPUs, and the Intel depth fixes of the base.
* Settings > Game: free play, the game's language (Japanese, English, Spanish, Portuguese, Italian) and region,
  written into the game's own settings in its SRAM.
* Widescreen 16:9: the 3D backdrops fill the wide screen; full-screen pictures stay 4:3 with black bars.
* Cheats: infinite lives for player 1 and 2. Save states, screenshots, updater, online play (lockstep).
* Original icon and launcher; Spanish and English menus.

## Releases

Pushing a tag `v*` runs `.github/workflows/release.yml`, which builds both packages
(`base/tools/package_windows.sh dblue`, `base/tools/package_linux.sh dblue`) and publishes them.

## Building from source

```
git clone --recursive https://github.com/PocketLucho/Dolphin-Blue---Recomp
# Windows package (program + builder), cross-compiled from Linux:
LLVM_MINGW=/path/to/llvm-mingw-20251104-ucrt-ubuntu-22.04-x86_64 base/tools/package_windows.sh dblue dist
# Linux package:
base/tools/package_linux.sh dblue dist
```

Everything specific to this game is in `dblue/` (`game.env`, the profile `game/game.cpp`, `seeds.txt`, icon,
docs). Technical notes: [dblue/docs/TECHNICAL.md](dblue/docs/TECHNICAL.md); development log (Spanish):
[dblue/docs/STATUS.es.md](dblue/docs/STATUS.es.md).

## Legal

* This project is licensed under the **GNU GPL v2** (see `LICENSE`; the base derives from Flycast).
* Dolphin Blue is © Sammy. This project is not affiliated with or endorsed by Sammy or Sega.
* `dblue/seeds.txt` only lists addresses of code entry points, used to guide the decoder.
