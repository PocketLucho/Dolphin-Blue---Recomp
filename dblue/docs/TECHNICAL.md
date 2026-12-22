# Technical overview

> **2026-12-22: the game now runs on the common base** (`base/`, DC-PC-Base-comun) instead of its own Flycast
> fork. The Atomiswave board described below is the base's `Board::Atomiswave`
> (`base/core/vnba/naomi/vnba_atomiswave.cpp`, the BIOS flash in `base/core/vnba/board/vnba_nvmem.cpp`, the
> bus in `vnba_bus.cpp`); the game's profile is `dblue/game/game.cpp` (ROM set, BIOS, cheats, SRAM settings,
> code segment P1 and FPSCR RM=0). Paths below such as `core/game_config.h` or `core/hw/sh4/aot/` refer to the
> earlier fork; the generator, executor and boot snapshot work the same way in the base.

DOLPHIN BLUE - RECOMP reuses the Virtua NBA - Recomp framework (internal prefix `vnba`). Everything that ties it
to this game and to the Atomiswave board is in [`core/game_config.h`](../../core/game_config.h).

## The Atomiswave compared with the NAOMI

| | NAOMI (Virtua NBA) | Atomiswave (Dolphin Blue) |
|---|---|---|
| Main RAM | 32 MB | 16 MB (`RAM_MASK` 0x00FFFFFF) |
| BIOS | 2 MB mask ROM, one per region | 128 KB flash: lower half boot code (write protected), upper half board settings |
| Non-volatile memory | 32 KB SRAM | 128 KB SRAM at 0x00200000 |
| Cartridge | M1/M2/M4, program DMA from the ROM board | encrypted Atomiswave cartridge (key in `ax0401f01.bin`), EPR offset registers at 0x005F7000 |
| Controls | JVS through the Maple bus | memory mapped at 0x00600000 |
| G2 external area | DIMM / network board | nothing |

## Boot of Dolphin Blue

Measured with `VNBA_DMA_LOG` and `VNBA_AOT_MISSES`:

1. The BIOS (boot ROM, 0x00000000-0x00000962) DMAs the cartridge header (EPR offset 0, 0x100 bytes) to
   0x0C010000, checks it, then DMAs the program (EPR offset 0x100, 0x35FC60 bytes, decrypted by the cartridge)
   to 0x0C010000.
2. It jumps to **0xAC010000** (P2, uncached): the game's own start-up code, which sets up the caches and
   continues in P1 (0x8C......), where the whole game runs.
3. After that point the game never executes BIOS code. It only reads 8 bytes of the BIOS header
   (0x00000000-0x00000008, from 0x8C01792E-0x8C0179D8), measured with `VNBA_BIOS_WATCH`.

Differences with Virtua NBA that the framework had to learn:

* **Address segment.** Virtua NBA ran from P0 (0x0C......); Dolphin Blue runs from P1. Blocks are keyed by their
  full virtual address, so the static generator now emits each block for the segment that is actually executed
  (`GAME_CODE_SEGMENT`, `codeAddr()` in `aot_static.cpp`): P0 references become P1, P1/P2 ones are kept.
  With the old P0-only generation every block missed and ran on the interpreter fallback.
* **FPSCR.** Dolphin Blue runs with RM=0 (round to nearest), Virtua NBA with RM=1. Block identity includes
  `fpscr & 0x00180003`, so the generator decodes with `GAME_FPSCR_DEFAULT` (0x00040000) and its SZ=1 variant.
* **Program range** 0x0C010000-0x0C370000 (Virtua NBA: 0x0C020000-0x0C220000), entry 0x0C010000 (0x0C020500).
* Code copied by the game to low RAM (0x0C00F400, 0x0C00FA00) is outside the program image and is not
  write-tracked: it runs through the fallback (a handful of blocks).

## Pipeline

```
dolphin.zip ──► engine boots the game (BIOS once, then boot snapshot)
                 │  at the game entry point 0xAC010000 the program is in RAM
                 ▼
          static decoder (core/hw/sh4/aot/aot_static.cpp)
            seeds: dblue_seeds.txt + every code pointer found in the program image
            follows branches / fall-through / call returns, SZ=0 and SZ=1 FPU variants
                 │  each block → Flycast SHIL IR → C++ (core/hw/sh4/dyna/aot_emit.cpp)
                 ▼
          aot_split_dump(): 32 translation units + block table (~77,500 blocks)
                 │  clang (llvm-mingw) / g++ / zig c++
                 ▼
          dblue_game.dll / libdblue_game.so  ◄── loaded by the engine (core/hw/sh4/aot/aot_module.cpp)
```

Without a boot snapshot the builder runs the BIOS on Flycast's dynarec instead of the AOT executor; `compilePC`
stops when the game entry point is first reached, saves the snapshot and runs the generation.

`VNBA_GENERATE=<dir>` (with `VNBA_AOT=1`, `VNBA_AOT_DUMP`, `VNBA_AOT_STATIC`, `VNBA_AOT_STATIC_PTR=1`,
`VNBA_AOT_STATIC_SZ1=1`) makes the engine run this generation and exit. `vnba/builder/build_game.ps1` (Windows)
and `vnba/builder/build_game.sh` (Linux) drive it.

### Seeds

`vnba/builder/dblue_seeds.txt` lists code entry points (addresses only) observed while running the attract mode
and play sessions with the interpreter fallback (`VNBA_AOT_MISSES`), plus the entry point. The decoder follows
everything reachable from them and from the code pointers in the program image. The seeds include three 24,000-frame
two-player sessions that reach the later stages (random right-biased input, lives held with `VNBA_POKE`):
77,536 blocks. Coverage in those sessions: 25 blocks without precompiled code (the entry stub, which runs once
with RM=1, and the low-RAM routines), down from about 4,700 with the earlier seeds.

## Engine ↔ game module

The generated code only needs a handful of engine services (memory access slow paths, exceptions, SR/FPSCR
updates, interrupt check, opcode table for interpreter fallbacks, FSCA sine table). The module receives
them in an `AotHostApi` table (`core/hw/sh4/aot/aot_dll_api.h`); `aot_dll_shim.cpp` defines the matching
symbols inside the DLL, so the generated sources are identical for the linked-in and the DLL builds. The API
carries a version and `sizeof(Sh4Context)`; an incompatible module is rejected. The RAM mask is passed at run
time, so the same mechanism serves the 16 MB Atomiswave.

Block identity is `(vaddr, fpscr & 0x00180003, FNV-1a hash of the guest bytes)`. Several versions of the same
address can coexist; RAM pages holding generated code are write-protected and re-validated on change.

## Executor (core/hw/sh4/aot/aot_executor.cpp)

* Page directory dispatch `pageDir[pc >> 12][(pc & 0xfff) >> 1]` → slot with block versions.
* Cycle accounting identical to Flycast's dynarec (cycles charged up front, same block boundaries;
  the SSA optimizations that cross block boundaries are disabled when generating).
* Anything without a precompiled block runs through a cycle-exact interpreter fallback.
* Lockstep verifier against the interpreter: `VNBA_AOT_VERIFY=1` (linked-in builds only).

## Boot snapshot (core/hw/sh4/aot/aot_boot.cpp)

The first start runs the Atomiswave BIOS; at the game entry point the machine state plus the BIOS window the game
reads (0x000-0x0FF) are saved to `data/dblue_boot.state` (magic "DBOT"). The BIOS flash's upper half (settings) is
part of the serialized machine state. Later starts restore it and never need the BIOS. A reset re-arms the
restore. There is a single snapshot: the Atomiswave has one BIOS and no BIOS region.

## Own board pieces (core/vnba/board)

With `VNBA_OWN_BOARD` (default ON) the SH-4 interrupt controller, timer unit and DMA controller, and the
Atomiswave area-0 bus (`vnba_bus.cpp`: BIOS flash, SRAM, cartridge and system bus registers, PVR, the 0x00600000
input/coin block, AICA) replace Flycast's generic multi-system code.

## Verification

`vnba/tools/run_cmp.sh`: the reference (Flycast dynarec, `VNBA_AOT_DUMP=/dev/null` to get the same block
boundaries) and the AOT build both boot the BIOS with `VNBA_FIXED_RTC=1` and the same input script and write a
digest every 4096 timeslices (registers, PC, cycle counter, scheduler, RAM hash). Result over 3,600 frames
(27.5 million timeslices, attract + play): identical registers on every line. The RAM hash differs on 27 of
6,735 lines and converges again: host timing leaks into guest memory there (Flycast behaves the same way
run against itself under different load), so runs to compare must be made under the same load.

## Game-specific data

* **Cheats** (`core/cheats.cpp`): lives of player 1 at 0x0C2486C8 and of
  player 2 at 0x0C2486CC (32 bits, 0 = not playing, the HUD shows the value minus one). Both verified in a two-player run.
  Score of player 1 at 0x0C2486A0.
* **Widescreen**: no native 16:9 mode; the option uses Flycast's widescreen rendering (`VNBA_WS_MODE=on|off`).
  Flat 2D primitives (all vertices at one depth) spanning exactly the 640-pixel width, sprites or strips, are
  stretched by 4/3 around the centre in the TA (`vnba_sprite_widen`, `core/hw/pvr/ta_vtx.cpp`): the attract and
  story screens draw their letterbox bands and colour tints that way. `VNBA_WIDE_DEBUG=1` prints the wide primitives.
* **Game settings in SRAM**: the game's system menu (Sammy's sx library) keeps each setting group as two copies of a
  32-byte record: data, CRC-32 (zlib, over the record with the CRC field zeroed), name. `SXA_SYSTEM_SETTING`
  (8 bytes): [1] area 0-3, [2] language 0-4 (Japanese, English, Spanish, Portuguese, Italian), [3] advertise sound,
  [4] volume. `SXA_CREDIT_CONF` (12 bytes): [0] game mode, 1 = free play. The menu's choices are written into those
  records at every boot (`aot_boot.cpp`); a fresh SRAM gets the records at 0x120/0x140 and 0x220/0x240 with the
  game's defaults. The language is read once at start-up, so a change resets the game.
* **SRAM and the boot snapshot**: the snapshot carries the SRAM of the machine it was taken on; after restoring it the
  player's saved SRAM / flash files are loaded again (`nvmem::reloadSavedFiles`), so settings, records and
  bookkeeping persist.

## Useful environment variables

| Variable | Effect |
|---|---|
| `VNBA_AOT=0/1` | force dynarec / AOT executor |
| `VNBA_GAME_MODULE_PATH` | path of the game module |
| `VNBA_BOOT_SNAPSHOT`, `VNBA_BIOS_BOOT=1` | snapshot file / ignore it |
| `VNBA_WS_MODE=on|off` | widescreen |
| `VNBA_FIXED_RTC=1` | deterministic runs |
| `VNBA_CHEATS=1` | enable the built-in cheats (tests) |
| `VNBA_AOT_VERIFY=1`, `VNBA_AOT_STATS=1`, `VNBA_AOT_MISSES=file` | debugging |
| `VNBA_DMA_LOG=file` | cartridge DMA transfers (EPR offset, destination, length, PC) |
| `VNBA_BIOS_WATCH=1` | report BIOS reads/execution after the entry point |
| `VNBA_FRAME_DUMP=f1,f2..`, `VNBA_FRAME_DUMP_DIR` | main RAM + SH-4 on-chip RAM dumps at those frames |
| `VNBA_SLICE_TRACE`, `VNBA_SLICE_DIGEST` | per-timeslice trace / digest |
| `VNBA_PROF=from,to`, `VNBA_PEEK`, `VNBA_POKE`, `VNBA_TA_LOG` | analysis tools |

## Test frontend

`vnba/host/lr_headless.cpp` runs the libretro core without a window (EGL), saves frames, replays input scripts
(`<frame> <port> <button> <0|1>`, `vnba/tools/input1.txt`: coins, start and a short play session) and can dump RAM
(`LR_RAMDUMP_FRAME`, `LR_RAMDUMP_FILE`) or hash it every frame (`LR_RAMHASH`). Put `awbios.zip` in `<sysdir>/dc/`.
