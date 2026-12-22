// Dolphin Blue (Sammy Atomiswave, 2003): what the NAOMI recompilation base needs to know about it.
// The Atomiswave board (16 MB of RAM, flash BIOS, encrypted cartridge, Maple controllers) is the
// base's Board::Atomiswave. The game's code runs in P1 (0x8C......) with FPSCR RM=0.
#include "vnba/game/vnba_game.h"
#include "types.h"
#include "hw/flashrom/nvmem.h"
#include "hw/maple/maple_devs.h"	// NAOMI_*_KEY
#include "cfg/option.h"
#include <zlib.h>
#include <cstring>
#include <iterator>

extern float vnba_fullwidth_widen;

namespace {

using namespace vnba::game;

// ---- cartridge (MAME set "dolphin"): the cartridge's 8-bit key is 0x40
const RomFile k_dolphin[] = {
	{ "ax0401p01.ic18", 0x0000000, 0x0800000, 0x195d6328 },
	{ "ax0401m01.ic11", 0x1000000, 0x1000000, 0x5e5dca57 },
	{ "ax0402m01.ic12", 0x2000000, 0x1000000, 0x77dd4771 },
	{ "ax0403m01.ic13", 0x3000000, 0x1000000, 0x911d0674 },
	{ "ax0404m01.ic14", 0x4000000, 0x1000000, 0xf82a4ca3 },
	{ "ax0405m01.ic15", 0x5000000, 0x1000000, 0xb88298d7 },
};
const RomSet kSets[] = {
	{ "dolphin", "Dolphin Blue", k_dolphin, (int)std::size(k_dolphin) },
};

// ---- BIOS: awbios.zip (Sammy version, 64 KB of code: the lower half of the 128 KB flash)
const BiosFile kBios[] = { { -1, "bios0.ic23", 0x719b2b0b }, { -1, "bios1.ic23", 0xd3e80a9f } };

// After the entry point the game only reads the BIOS header
const BiosWindow kBiosWindows[] = { { 0x000000, 0x100 } };

// three buttons, the joystick, start and the cabinet switches
const Button kButtons[] = {
	{ NAOMI_BTN0_KEY, "SHOOT" }, { NAOMI_BTN1_KEY, "JUMP" }, { NAOMI_BTN2_KEY, "SPECIAL" },
	{ NAOMI_UP_KEY, "" }, { NAOMI_DOWN_KEY, "" }, { NAOMI_LEFT_KEY, "" }, { NAOMI_RIGHT_KEY, "" },
	{ NAOMI_START_KEY, "" },
	{ NAOMI_COIN_KEY, "" }, { NAOMI_TEST_KEY, "" }, { NAOMI_SERVICE_KEY, "" },
};

// lives: 32 bits, 0 = not playing (the HUD shows the value minus one)
const Cheat kCheats[] = {
	{ "Vidas infinitas (jugador 1)", "Infinite lives (player 1)", 0x002486C8, 4, 4, true },
	{ "Vidas infinitas (jugador 2)", "Infinite lives (player 2)", 0x002486CC, 4, 4, true },
};

// ---- the game's own settings (Settings > Game), written into its SRAM records ----
const char *const kAreaEs[] = { "Japón", "Norteamérica", "Europa", "Otra" };
const char *const kAreaEn[] = { "Japan", "North America", "Europe", "Other" };
const char *const kLangEs[] = { "Japonés", "Inglés", "Español", "Portugués", "Italiano" };
const char *const kLangEn[] = { "Japanese", "English", "Spanish", "Portuguese", "Italian" };
enum { OPT_FREEPLAY, OPT_LANGUAGE, OPT_AREA };
const Option kOptions[] = {
	{ "freeplay", "Juego libre", "Free play", nullptr, nullptr, 2, 1,
		"Sin monedas: Start para empezar o continuar.", "No coins: Start to begin or continue." },
	{ "language", "Idioma del juego", "Game language", kLangEs, kLangEn, 5, 1,
		"Textos de la historia y de los menús del juego.", "The game's story and menu texts." },
	{ "area", "Región", "Region", kAreaEs, kAreaEn, 4, 1,
		"Avisos y textos del país.", "The country's notices and texts." },
};

// The game's system menu (Sammy's sx library) keeps each setting group as two copies of a 32-byte
// record: data, CRC-32 (zlib, over the record with the CRC zeroed), name. Found by name. A fresh
// SRAM (the boot snapshot is taken before the game formats it) has none: they are created where
// and with the defaults the game itself uses.
struct SramRecord { const char *name; u32 dataSize; u32 offsets[2]; u8 defaults[12]; };
const SramRecord kSystem{ "SXA_SYSTEM_SETTING", 8, { 0x220, 0x240 }, { 0, 0, 0, 0, 15, 0, 0, 0 } };	// [1] area, [2] language
const SramRecord kCredit{ "SXA_CREDIT_CONF", 12, { 0x120, 0x140 }, { 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0 } };	// [0] free play
constexpr u32 kRecord = 0x20;

void seal(u8 *rec, const SramRecord& r)
{
	memset(rec + r.dataSize, 0, 4);
	const u32 crc = (u32)crc32(0, rec, kRecord);
	memcpy(rec + r.dataSize, &crc, 4);
}

template<typename F>
int forEachRecord(const SramRecord& r, F f)
{
	u8 *sram = nvmem::getFlashData();
	if (sram == nullptr || settings.platform.flash_size < 0x400)
		return 0;
	const size_t nameLen = strlen(r.name);
	const u32 nameOff = r.dataSize + 4;
	int found = 0;
	for (u32 i = nameOff; i + kRecord - nameOff <= settings.platform.flash_size; i++) {
		if (memcmp(sram + i, r.name, nameLen) != 0)
			continue;
		u8 *rec = sram + i - nameOff;
		u8 tmp[kRecord];
		memcpy(tmp, rec, kRecord);
		u32 stored;
		memcpy(&stored, tmp + r.dataSize, 4);
		memset(tmp + r.dataSize, 0, 4);
		if ((u32)crc32(0, tmp, kRecord) != stored)
			continue;
		found++;
		f(rec);
	}
	return found;
}

void writeSetting(const SramRecord& r, u32 offset, u8 value)
{
	if (forEachRecord(r, [](u8 *) {}) == 0) {
		u8 *sram = nvmem::getFlashData();
		if (sram == nullptr || settings.platform.flash_size < 0x400)
			return;
		for (u32 off : r.offsets)
			for (u32 i = 0; i < kRecord; i++)
				if (sram[off + i] != 0)
					return;	// not a fresh SRAM: leave it to the game
		for (u32 off : r.offsets) {
			u8 *rec = sram + off;
			memset(rec, 0, kRecord);
			memcpy(rec, r.defaults, r.dataSize);
			strncpy((char *)rec + r.dataSize + 4, r.name, kRecord - r.dataSize - 4);
			seal(rec, r);
		}
	}
	forEachRecord(r, [&](u8 *rec) { rec[offset] = value; seal(rec, r); });
}

// after the boot (snapshot restored or taken) and every reset, before the game reads its SRAM
// Widescreen: the game's characters, enemies and HUD are 2D sprites placed on a 640-pixel screen (only
// the backdrops are 3D), so there is no camera to widen. The picture keeps its proportions and the wide
// frame shows what the game draws beyond the 4:3 edges; 2D layers drawn over the whole 640 pixels (black
// bands, colour veils, story backdrops) are widened to the whole frame.
void applyPatches(Widescreen mode)
{
	const bool wide = mode != Widescreen::Off;
	config::Widescreen.override(wide);
	config::ScreenStretching.override(100);
	vnba_fullwidth_widen = wide ? 4.f / 3.f : 1.f;

	writeSetting(kCredit, 0, (u8)option(OPT_FREEPLAY));
	writeSetting(kSystem, 2, (u8)option(OPT_LANGUAGE));
	writeSetting(kSystem, 1, (u8)option(OPT_AREA));
}

// the program image: the BIOS copies it to 0x0C010000 and jumps to 0xAC010000; the game then runs
// in P1 with FPSCR RM=0 (round to nearest), DN=1
constexpr u32 PROG_START = 0x0C010000, PROG_END = 0x0C370000;

const Profile kProfile = {
	"dblue", NAOMI_GAME_TITLE, "Dolphin Blue Recomp", { "DOLPHIN", "BLUE" }, 0,
	{ 0x7FD8F0, 0x1E90C8 }, 1, NAOMI_GAME_EXE,
	"dolphin.zip", kSets, (int)std::size(kSets), 0x08000000,
	NAOMI_GAME_BIOS_ZIP, kBios, (int)std::size(kBios), 0x20000,
	PROG_START, PROG_START, PROG_END, kBiosWindows, (int)std::size(kBiosWindows),
	kButtons, (int)std::size(kButtons), 0,
	NAOMI_GAME_REPO, NAOMI_GAME_PKG "-win64.zip", NAOMI_GAME_PKG "-linux-x64.tar.gz",
	"CONSTRUIR_JUEGO.bat", "build_game.sh",
	kCheats, (int)std::size(kCheats), true, applyPatches, nullptr, nullptr, nullptr,
	kOptions, (int)std::size(kOptions),
	nullptr, 0, nullptr,
	Board::Atomiswave, 0x40,
	false,
	0x80000000u,	// code in P1
	0x00040000u,	// FPSCR: PR=0 SZ=0 RM=0 DN=1
};

} // namespace

namespace vnba::game {

const Profile& profile() { return kProfile; }

} // namespace vnba::game
