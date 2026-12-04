#!/bin/bash
# deterministic guest-time comparison: reference (Flycast dynarec, strict blocks) vs AOT, both booting the BIOS
# (sys/ holds dc/awbios.zip). Registers must match on every line; the RAM hash can differ briefly
# where host timing leaks into guest memory (same in Flycast itself).
cd "${VNBA_WORK:?set VNBA_WORK to your work folder (roms/, sys/, boot.state, host/lr_headless)}"
export VNBA_FIXED_RTC=1
N=${1:-12000}
VNBA_AOT_DUMP=/dev/null VNBA_SLICE_DIGEST=$PWD/D1/digest.txt timeout 1500 ./host/lr_headless ${CORE_REF:?path to the reference flycast_libretro.so} roms/dolphin.zip $PWD/sys $N D1 0 input1.txt > D1/log.txt 2>&1
echo DONE >> D1/log.txt
VNBA_BIOS_BOOT=1 VNBA_SLICE_DIGEST=$PWD/D2/digest.txt timeout 1500 ./host/lr_headless ${CORE_AOT:?path to flycast_libretro.so built with the blocks} roms/dolphin.zip $PWD/sys $N D2 0 input1.txt > D2/log.txt 2>&1
echo DONE >> D2/log.txt
