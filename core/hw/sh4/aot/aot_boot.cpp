// BIOS-free boot for the Dolphin Blue recompilation (Atomiswave).
//
// The Atomiswave BIOS only has to run once: when the game reaches its entry point (GAME_ENTRY,
// 0x0C010000, see game_config.h) the complete machine state is captured into a boot snapshot.
// Later launches restore that snapshot instead of running the BIOS, so awbios.zip is no longer
// needed.
//
// After the entry point the game never executes BIOS code. The Atomiswave BIOS is a 128 KB flash:
// its upper half (board settings) is part of the machine state, and the few bytes of the lower,
// write-protected half that the game still reads (BIOS_WINDOWS) are stored in the snapshot.
//
// Environment:
//   VNBA_BOOT_SNAPSHOT=path   snapshot file (default: <data dir>/dblue_boot.state)
//   VNBA_BIOS_BOOT=1          ignore the snapshot and boot through the BIOS
#include "aot_boot.h"
#include "game_config.h"
#include "types.h"
#include "serialize.h"
#include "stdclass.h"
#include <zlib.h>
#include <nowide/cstdio.hpp>
#include "hw/flashrom/nvmem.h"
#include "hw/sh4/sh4_mmr.h"
#include "hw/sh4/sh4_if.h"
#include "hw/sh4/modules/mmu.h"
#include "hw/mem/addrspace.h"
#include "cfg/option.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <iterator>
#include <cmath>

namespace {

constexpr u32 MAGIC = 0x544F4244;	// "DBOT"
constexpr u32 FORMAT = 1;
// Lower (boot code) half of the BIOS flash read by the game after its entry point, measured with
// VNBA_BIOS_WATCH. The upper half (settings) is serialized with the machine state.
struct Window { u32 start, size; };
constexpr Window BIOS_WINDOWS[] = {
	{ 0x000000, 0x100 },
};
constexpr u32 windowBytes()
{
	u32 n = 0;
	for (const Window& w : BIOS_WINDOWS)
		n += w.size;
	return n;
}
constexpr u32 GAME_ENTRY_PC = GAME_ENTRY;

struct Header {
	u32 magic;
	u32 format;
	u32 entry;
	u32 biosWindows;
	u32 biosWindowBytes;
	u32 stateSize;
	u32 compressedSize;
};

bool checked, available, captured, restored;
std::string path;

// Atomiswave: a single BIOS and no BIOS region, so a single snapshot
std::string defaultSnapshotPath()
{
	return get_writable_data_path(GAME_BOOT_SNAPSHOT);
}

bool validSnapshot(const std::string& file)
{
	FILE *f = nowide::fopen(file.c_str(), "rb");
	if (f == nullptr)
		return false;
	Header h{};
	bool ok = fread(&h, sizeof(h), 1, f) == 1 && h.magic == MAGIC && h.format == FORMAT && h.entry == GAME_ENTRY_PC;
	fclose(f);
	return ok;
}

void init()
{
	if (checked)
		return;
	checked = true;
	if (const char *p = getenv("VNBA_BOOT_SNAPSHOT"))
		path = p;
	else
		path = defaultSnapshotPath();
	if (getenv("VNBA_BIOS_BOOT") != nullptr)
		return;
	available = validSnapshot(path);
	INFO_LOG(BOOT, "Boot snapshot %s: %s", path.c_str(), available ? "found" : "not found");
}

} // namespace

// ---- Widescreen ----
// Dolphin Blue has no native 16:9 mode. The product's "Widescreen 16:9" option uses Flycast's
// widescreen rendering (geometry outside the 4:3 area is drawn instead of clipped); the HUD stays
// in 4:3. VNBA_WS_MODE=off|on overrides the setting.
static bool wsEnabled()
{
	const char *e = getenv("VNBA_WS_MODE");
	if (e != nullptr)
		return strcmp(e, "off") != 0;
#ifdef VNBA_PRODUCT
	// own key: config::Widescreen is overridden while the game runs
	return config::loadBool(GAME_CONFIG_SECTION, "Widescreen", false);
#else
	return false;
#endif
}

bool vnba_native_widescreen()
{
	return wsEnabled();
}

// Per-block hooks of the executor (aot_hook_pc): none needed by this game
void aot_run_hook(u32 pc, Sh4Context *ctx)
{
}

static void applyGamePatches()
{
	extern float vnba_sprite_squeeze;
	extern bool vnba_sprite_fill_edges;
	vnba_sprite_squeeze = 1.f;
	vnba_sprite_fill_edges = false;
	config::ScreenStretching.override(100);
	config::Widescreen.override(wsEnabled());
	NOTICE_LOG(BOOT, "%s: widescreen %s", GAME_SHORT_NAME, wsEnabled() ? "on" : "off");
}

bool aot_boot_snapshot_available()
{
	init();
	return available;
}

// Kept for the callers of the NAOMI version (one snapshot per BIOS region there): with a single
// snapshot there is nothing else to fall back to.
bool aot_boot_use_fallback()
{
	init();
	return available;
}

// Called before every block dispatch until the snapshot is captured or restored.
// Returns true if the machine state was replaced (the caller must re-read the context).
// After a reset the machine restarts from the BIOS entry point: boot from the snapshot again.
void aot_boot_rearm()
{
	if (!checked)
		return;
	restored = false;
	if (!available && getenv("VNBA_BIOS_BOOT") == nullptr)
		available = validSnapshot(path);	// captured during this session
}

bool aot_boot_hook(u32 pc)
{
	init();
	if (available && !restored)
	{
		restored = true;
		FILE *raw = nowide::fopen(path.c_str(), "rb");
		Header h{};
		if (raw == nullptr || fread(&h, sizeof(h), 1, raw) != 1)
		{
			if (raw) fclose(raw);
			throw FlycastException("Cannot read boot snapshot " + path);
		}
		if (h.biosWindows != std::size(BIOS_WINDOWS) || h.biosWindowBytes != windowBytes())
		{
			fclose(raw);
			throw FlycastException("Incompatible boot snapshot " + path);
		}
		std::vector<u8> window(h.biosWindowBytes);
		std::vector<u8> packed(h.compressedSize);
		std::vector<u8> state(h.stateSize);
		bool ok = fread(window.data(), 1, window.size(), raw) == window.size()
				&& fread(packed.data(), 1, packed.size(), raw) == packed.size();
		fclose(raw);
		uLongf outLen = state.size();
		if (!ok || uncompress(state.data(), &outLen, packed.data(), packed.size()) != Z_OK || outLen != state.size())
			throw FlycastException("Corrupted boot snapshot " + path);

		Deserializer deser(state.data(), state.size());
		dc_deserialize(deser);
		mmu_set_state();
		u8 *bios = nvmem::getBiosData();
		u32 off = 0;
		for (const Window& w : BIOS_WINDOWS)
		{
			memcpy(bios + w.start, window.data() + off, w.size);
			off += w.size;
		}
		NOTICE_LOG(BOOT, "Booted from snapshot (BIOS-free), pc %08x", Sh4cntx.pc);
		applyGamePatches();
		return true;
	}
	if (!available && !captured && (pc & 0x1FFFFFFF) == GAME_ENTRY_PC)
	{
		captured = true;
		struct PatchAfterCapture { ~PatchAfterCapture() { applyGamePatches(); } } patchAfter;	// keep the snapshot pristine
		Serializer dry;
		dc_serialize(dry);
		std::vector<u8> state(dry.size());
		Serializer ser(state.data(), state.size());
		dc_serialize(ser);

		uLongf packedLen = compressBound(state.size());
		std::vector<u8> packed(packedLen);
		if (compress2(packed.data(), &packedLen, state.data(), state.size(), 6) != Z_OK)
			return false;
		Header h{ MAGIC, FORMAT, GAME_ENTRY_PC, (u32)std::size(BIOS_WINDOWS), windowBytes(), (u32)state.size(), (u32)packedLen };
		std::vector<u8> window;
		for (const Window& w : BIOS_WINDOWS)
			window.insert(window.end(), nvmem::getBiosData() + w.start, nvmem::getBiosData() + w.start + w.size);
		FILE *raw = nowide::fopen(path.c_str(), "wb");
		if (raw == nullptr)
		{
			WARN_LOG(BOOT, "VNBA: cannot write boot snapshot %s", path.c_str());
			return false;
		}
		bool ok = fwrite(&h, sizeof(h), 1, raw) == 1
				&& fwrite(window.data(), 1, window.size(), raw) == window.size()
				&& fwrite(packed.data(), 1, packedLen, raw) == packedLen;
		fclose(raw);
		if (!ok)
		{
			WARN_LOG(BOOT, "VNBA: error writing boot snapshot %s", path.c_str());
			remove(path.c_str());
			return false;
		}
		NOTICE_LOG(BOOT, "Boot snapshot saved to %s (%zu bytes of state, %lu compressed)", path.c_str(), state.size(), (unsigned long)packedLen);
		return true;	// at the game entry point: same moment as a snapshot restore
	}
	return false;
}

bool aot_boot_pending()
{
	init();
	return available ? !restored : !captured;
}

bool aot_boot_bios_free()
{
	return restored;
}

bool aot_bios_window(u32 addr)
{
	for (const Window& w : BIOS_WINDOWS)
		if (addr >= w.start && addr < w.start + w.size)
			return true;
	return false;
}

// --- Builder without a boot snapshot: BIOS on the dynarec ---------------------------------
bool aot_dynarec_boot_watch;

bool aot_generate_with_dynarec()
{
	static const bool v = [] {
		if (getenv("VNBA_GENERATE") == nullptr || getenv("VNBA_AOT_STATIC") == nullptr || getenv("VNBA_BIOS_BOOT") != nullptr)
			return false;
		std::string file;
		if (const char *p = getenv("VNBA_BOOT_SNAPSHOT"))
			file = p;
		else
			file = defaultSnapshotPath();
		return !validSnapshot(file);
	}();
	aot_dynarec_boot_watch = v;
	return v;
}

// Called by the dynarec when it first reaches the game entry point.
void aot_dynarec_entry_hook(u32 pc)
{
	aot_dynarec_boot_watch = false;
	Sh4cntx.pc = pc;
	if (!aot_boot_hook(pc))
		return;
	NOTICE_LOG(BOOT, "VNBA: BIOS boot done on the dynarec, generating the game code");
	void aot_run_generation();
	aot_run_generation();
}
