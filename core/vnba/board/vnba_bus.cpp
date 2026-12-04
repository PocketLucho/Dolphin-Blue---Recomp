// DOLPHIN BLUE - RECOMP: own Atomiswave "area 0" bus (phase 2, from Virtua NBA - Recomp's NAOMI bus).
// Used instead of Flycast's multi-system dispatcher (holly/sb_mem.cpp) when VNBA_OWN_BOARD is on
// and the board is an Atomiswave. Only what an Atomiswave has: no GD-ROM, modem, NAOMI G2 devices
// (DIMM, network board) or System SP paths.
//
//   0x00000000-0x0001FFFF  BIOS flash (128 KB)  0x005F8000-0x005F9FFF  TA / PVR core registers
//   0x00200000-0x0021FFFF  SRAM (128 KB)        0x00600000-0x006007FF  Atomiswave I/O (controls, coins)
//   0x005F6800-0x005F7CFF  system bus (SB)      0x00700000-0x00707FFF  AICA sound registers
//   0x005F7000-0x005F70FF  Atomiswave cartridge 0x00710000-0x0071000B  AICA real time clock
//                                               0x00800000-0x00FFFFFF  AICA sound RAM
// Differences with the NAOMI bus: the BIOS is a writable flash (its upper half keeps the board
// settings), the inputs are memory mapped at 0x00600000 instead of going through the JVS/Maple bus,
// and nothing answers in the G2 external area (0x01000000-0x01FFFFFF).
// Addresses 0x02000000-0x03FFFFFF mirror the above without BIOS and SRAM.
#include "types.h"
#include "game_config.h"
#include "hw/vnba_mmio_log.h"
#include "hw/holly/sb.h"
#include "hw/holly/sb_mem.h"
#include "hw/aica/aica_if.h"
#include "hw/flashrom/nvmem.h"
#include "hw/naomi/naomi.h"
#include "hw/naomi/atomiswave.h"
#include "hw/pvr/pvr_mem.h"
#include "hw/mem/addrspace.h"

namespace {

template<typename T, bool Mirror>
T DYNACALL readArea0(u32 paddr)
{
	constexpr u32 sz = sizeof(T);
	vnba_mmio('R', paddr, sz);
	const u32 addr = paddr & 0x01ffffff;
	switch (addr >> 21) {
	case 0:	// BIOS flash
		if (addr < GAME_BIOS_SIZE)
			return Mirror ? 0 : (T)nvmem::readBios(addr, sz);
		break;
	case 1:	// SRAM
		if (addr < 0x00200000 + settings.platform.flash_size)
			return Mirror ? 0 : (T)nvmem::readFlash(addr, sz);
		break;
	case 2:
		if (addr >= 0x005F7000 && addr <= 0x005F70FF)
			return (T)ReadMem_naomi(addr, sz);	// cartridge registers (AWCartridge)
		if (addr >= 0x005F6800 && addr <= 0x005F7CFF)
			return (T)sb_ReadMem(paddr);
		if (addr >= 0x005F8000 && addr <= 0x005F9FFF)
			return sz == 4 ? (T)pvr_ReadReg(paddr) : 0;	// 32-bit registers only
		break;
	case 3:
		if (addr <= 0x006007FF)
			return (T)atomiswave::readMem_A0_006(addr, sz);
		if (addr >= 0x00700000 && addr <= 0x00707FFF)
			return aica::readAicaReg<T>(addr);
		if (addr >= 0x00710000 && addr <= 0x0071000B)
			return aica::readRtcReg<T>(addr);
		break;
	case 4: case 5: case 6: case 7:	// sound RAM
		return ReadMemArr<T>(&aica::aica_ram[0], addr & ARAM_MASK);
	default:	// G2 external area: nothing on an Atomiswave
		return 0;
	}
	DEBUG_LOG(MEMORY, "area 0: read%d from unassigned %08x", sz * 8, addr);
	return 0;
}

template<typename T, bool Mirror>
void DYNACALL writeArea0(u32 paddr, T data)
{
	constexpr u32 sz = sizeof(T);
	vnba_mmio('W', paddr, sz);
	const u32 addr = paddr & 0x01ffffff;
	switch (addr >> 21) {
	case 0:	// BIOS flash: the upper half (settings) can be programmed
		if (!Mirror && addr < GAME_BIOS_SIZE) {
			nvmem::writeAWBios(addr, data, sz);
			return;
		}
		break;
	case 1:
		if (!Mirror && addr < 0x00200000 + settings.platform.flash_size) {
			nvmem::writeFlash(addr, data, sz);
			return;
		}
		break;
	case 2:
		if (addr >= 0x005F7000 && addr <= 0x005F70FF) { WriteMem_naomi(addr, data, sz); return; }
		if (addr >= 0x005F6800 && addr <= 0x005F7CFF) { sb_WriteMem(paddr, data); return; }
		if (addr >= 0x005F8000 && addr <= 0x005F9FFF && sz == 4) { pvr_WriteReg(paddr, data); return; }
		break;
	case 3:
		if (addr <= 0x006007FF) { atomiswave::writeMem_A0_006(addr, data, sz); return; }
		if (addr >= 0x00700000 && addr <= 0x00707FFF) { aica::writeAicaReg(addr, data); return; }
		if (addr >= 0x00710000 && addr <= 0x0071000B) { aica::writeRtcReg(addr, data); return; }
		break;
	case 4: case 5: case 6: case 7:
		WriteMemArr(&aica::aica_ram[0], addr & ARAM_MASK, data);
		return;
	default:	// G2 external area: nothing on an Atomiswave
		return;
	}
	DEBUG_LOG(MEMORY, "area 0: write%d to unassigned %08x = %x", sz * 8, addr, (u32)data);
}

} // namespace

// Called by map_area0_init() for Atomiswave boards
void vnba_bus_register(addrspace::handler& area0, addrspace::handler& mirror)
{
	area0 = addrspace::registerHandler(readArea0<u8, false>, readArea0<u16, false>, readArea0<u32, false>,
			writeArea0<u8, false>, writeArea0<u16, false>, writeArea0<u32, false>);
	mirror = addrspace::registerHandler(readArea0<u8, true>, readArea0<u16, true>, readArea0<u32, true>,
			writeArea0<u8, true>, writeArea0<u16, true>, writeArea0<u32, true>);
}
