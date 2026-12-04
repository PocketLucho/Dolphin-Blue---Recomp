// DOLPHIN BLUE - RECOMP: everything that ties the recompilation framework (inherited from
// Virtua NBA - Recomp, internal prefix "vnba") to this particular game and board.
#pragma once

// ---- Product ----
#define GAME_WINDOW_TITLE   "DOLPHIN BLUE - RECOMP"
#define GAME_PRODUCT_NAME   "Dolphin Blue Recompiled"
#define GAME_SHORT_NAME     "Dolphin Blue"
#define GAME_ROM_ZIP        "dolphin.zip"	// MAME romset name
#define GAME_BIOS_ZIP       "awbios.zip"	// Atomiswave BIOS (first start only)
#define GAME_BOOT_SNAPSHOT  "dblue_boot.state"
#define GAME_CONFIG_SECTION "dblue"

// ---- Atomiswave board ----
// Main RAM is 16 MB (NAOMI: 32 MB), sound RAM 8 MB, BIOS 128 KB of flash: the lower 64 KB hold the
// boot code (write protected), the upper 64 KB the board settings. SRAM 128 KB at 0x00200000.
#define GAME_BIOS_SIZE      0x20000

// ---- Game program ----
// The Atomiswave BIOS DMAs the cartridge header (EPR offset 0, 0x100 bytes) to 0x0C010000, then the
// program (EPR offset 0x100, 0x35FC60 bytes, decrypted by the cartridge) to 0x0C010000 and jumps
// to 0xAC010000. The program never runs BIOS code after that point.
#define GAME_ENTRY          0x0C010000u
#define GAME_PROG_START     0x0C010000u
#define GAME_PROG_END       0x0C370000u

// FPSCR the game runs with (PR=0, SZ=0, RM=0 round to nearest, DN=1). Virtua NBA used RM=1.
// The static generator decodes every block with this value and with SZ=1 (64-bit fmov).
#define GAME_FPSCR_DEFAULT  0x00040000u

// Address segment the game code runs from: P1 (0x8C......, cached). The entry stub runs from P2
// (0xAC010000). Virtua NBA ran from P0 (0x0C......). Blocks are keyed by their full address, so
// the generator emits code for the segment that is actually executed.
#define GAME_CODE_SEGMENT   0x80000000u
