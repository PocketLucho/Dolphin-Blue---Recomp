#pragma once
#include "types.h"
// BIOS-free boot (see aot_boot.cpp)
bool aot_boot_snapshot_available();
bool aot_boot_use_fallback();
bool aot_boot_pending();
void aot_boot_rearm();
bool aot_boot_hook(u32 pc);
bool aot_boot_bios_free();
bool aot_bios_window(u32 addr);

// The game's own settings, kept in the cartridge SRAM by its system menu (test mode):
// area (0 Japan, 1 North America, 2 Europe, 3 other), language (0 Japanese, 1 English,
// 2 Spanish, 3 Portuguese, 4 Italian) and free play (0/1).
enum AotGameSetting { AGS_AREA, AGS_LANGUAGE, AGS_FREEPLAY };
// Current value in SRAM, -1 if the game has not written its settings yet
int aot_game_setting(AotGameSetting s);
// Value chosen in this program's menu (-1 = keep the game's), applied at every boot
int aot_game_setting_choice(AotGameSetting s);
void aot_set_game_setting_choice(AotGameSetting s, int value);
