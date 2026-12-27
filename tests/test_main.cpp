#include "bios/bios_validator.h"
#include "loader/iso_loader.h"
#include "loader/elf_loader.h"
#include "core/memory/memory.h"
#include "core/ee/ee_interpreter.h"
#include "core/scheduler/interrupt_controller.h"
#include "core/system/emulator.h"
#include <iostream>
#include <vector>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <cassert>
#include <algorithm>
#include <string>

static int g_fail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::cerr << "[FAIL] " << msg << "\n"; ++g_fail; } else { std::cout << "[OK] " << msg << "\n"; } } while(0)

static void test_bios_validator_rejects_bad_size() {
    std::vector<uint8_t> buf(1234, 0xAA);
    auto r = retrops2::bios::validateBiosBuffer(buf.data(), buf.size());
    CHECK(!r.valid, "BIOS rejects bad size");
    CHECK(!r.error.empty(), "BIOS bad size has error");
}

static void test_bios_validator_accepts_4mb_nonzero() {
    std::vector<uint8_t> buf(4 * 1024 * 1024, 0);
    // Put some non-zero bytes and a region marker
    const char* marker = "Sony Computer Entertainment America";
    for (size_t i = 0; marker[i]; ++i) buf[0x100 + i] = (uint8_t)marker[i];
    buf[0] = 0xAA;
    auto r = retrops2::bios::validateBiosBuffer(buf.data(), buf.size());
    CHECK(r.valid, "BIOS accepts 4MB non-zero buffer");
    CHECK(r.region == "USA", "BIOS detects USA region marker");
}

static void test_bios_validator_rejects_zeroed() {
    std::vector<uint8_t> buf(4 * 1024 * 1024, 0);
    auto r = retrops2::bios::validateBiosBuffer(buf.data(), buf.size());
    CHECK(!r.valid, "BIOS rejects zeroed buffer");
}

static void test_iso_region_from_serial() {
    CHECK(retrops2::loader::regionFromSerial("SLUS_203.12") == "USA", "serial SLUS -> USA");
    CHECK(retrops2::loader::regionFromSerial("SLES_503.58") == "Europe", "serial SLES -> Europe");
    CHECK(retrops2::loader::regionFromSerial("SLPS_250.00") == "Japan", "serial SLPS -> Japan");
    CHECK(retrops2::loader::regionFromSerial("XXXX_000.00") == "Unknown", "unknown serial");
}

static void test_iso_inspect_missing_file() {
    auto r = retrops2::loader::inspectIso("no_such_file.iso");
    CHECK(!r.valid, "ISO missing file invalid");
    CHECK(!r.error.empty(), "ISO missing file has error");
}

static void test_iso_inspect_small_file() {
    const char* path = "tmp_small.iso";
    {
        std::ofstream f(path, std::ios::binary);
        f << "tiny";
    }
    auto r = retrops2::loader::inspectIso(path);
    std::remove(path);
    CHECK(!r.valid, "ISO too-small file invalid");
}

static void test_iso_inspect_finds_serial() {
    const char* path = "tmp_test.iso";
    {
        std::vector<uint8_t> buf(2 * 1024 * 1024, 0);
        const char* serial = "BOOT2 = cdrom0:\\SLUS_203.12;1";
        for (size_t i = 0; serial[i]; ++i) buf[0x1000 + i] = (uint8_t)serial[i];
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(buf.data()), buf.size());
    }
    auto r = retrops2::loader::inspectIso(path);
    std::remove(path);
    CHECK(r.valid, "ISO valid readable file");
    CHECK(r.serial == "SLUS_203.12", "ISO finds serial");
    CHECK(r.region == "USA", "ISO region from serial");
}

static void test_memory_ram_read_write() {
    retrops2::memory::Memory mem;
    mem.write32(0x00001000, 0x12345678);
    CHECK(mem.read32(0x00001000) == 0x12345678, "RAM read/write 32");
    CHECK(mem.read32(0x80001000) == 0x12345678, "RAM mirror via KSEG0");
    mem.write8(0x00001002, 0xAB);
    CHECK(mem.read8(0x00001002) == 0xAB, "RAM read/write 8");
}

static void test_memory_bios_load_and_read() {
    retrops2::memory::Memory mem;
    std::vector<uint8_t> bios(1024 * 1024, 0);
    bios[0] = 0xAA; bios[1] = 0xBB; bios[2] = 0xCC; bios[3] = 0xDD;
    std::string err;
    bool ok = mem.loadBios(bios.data(), bios.size(), err);
    CHECK(ok, "BIOS loads into memory");
    CHECK(mem.read32(0xBFC00000) == 0xDDCCBBAA, "BIOS readable at KSEG1 BIOS base");
    mem.write32(0xBFC00000, 0x0); // ROM write ignored
    CHECK(mem.read32(0xBFC00000) == 0xDDCCBBAA, "BIOS ROM write ignored");
}

static void test_emulator_bios_boot_diagnostics_synthetic() {
    // Synthetic 4MB BIOS image (NOT a real PS2 BIOS): validator marker + a tiny
    // program at the reset vector that polls INTC_STAT via MMIO.
    std::vector<uint8_t> bios(4 * 1024 * 1024, 0);
    const char* marker = "Sony Computer Entertainment America";
    for (size_t i = 0; marker[i]; ++i) bios[0x100 + i] = (uint8_t)marker[i];
    bios[0] = 0xAA;
    auto put32 = [&](size_t o, uint32_t v) {
        bios[o]=(uint8_t)v; bios[o+1]=(uint8_t)(v>>8); bios[o+2]=(uint8_t)(v>>16); bios[o+3]=(uint8_t)(v>>24);
    };
    put32(0x00, 0x3C011000); // LUI r1,0x1000
    put32(0x04, 0x3421F000); // ORI r1,r1,0xF000 (INTC_STAT)
    put32(0x08, 0x8C220000); // LW r2,0(r1)
    put32(0x0C, 0x1000FFFD); // BEQ r0,r0,-3 -> loop back to 0x08
    put32(0x10, 0x00000000); // NOP (delay slot)
    const char* path = "tmp_synthetic_bios.bin";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(bios.data()), (std::streamsize)bios.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init(), "synthetic BIOS emulator init");
    CHECK(emu.loadBios(path), "synthetic 4MB BIOS accepted by validation + load path");
    std::remove(path);
    CHECK(emu.status().state == retrops2::system::EmulatorState::BiosLoaded, "BIOS load sets BiosLoaded state");
    CHECK(emu.eePc() == 0xBFC00000u, "EE PC starts at 0xBFC00000 reset vector");

    std::string report = emu.runBiosDiagnosticAndReport(200, 8);
    CHECK(report.find("steps=200") != std::string::npos, "BIOS diagnostic report executes from reset vector");
    CHECK(report.find("pc=0x") != std::string::npos, "BIOS report includes CPU state");
    CHECK(report.find("mmio_top:") != std::string::npos, "BIOS report includes MMIO top summary");
    CHECK(report.find("INTC_STAT") != std::string::npos, "BIOS report names polled INTC_STAT register");
    CHECK(emu.lastRunSummary().exceptions == 0, "synthetic BIOS poll loop raises no exceptions");
    CHECK(emu.status().state != retrops2::system::EmulatorState::Error, "synthetic BIOS run does not poison emulator state");
}

static void test_ee_interpreter_basic_ops() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0);
    mem.write32(0, 0x3C011234);  // LUI r1, 0x1234
    mem.write32(4, 0x34215678);  // ORI r1, r1, 0x5678
    mem.write32(8, 0x24220001);  // ADDIU r2, r1, 1
    mem.write32(12, 0xAC020100); // SW r2, 0x100(r0)
    mem.write32(16, 0x8C030100); // LW r3, 0x100(r0)
    mem.write32(20, 0x10430001); // BEQ r2, r3, +1
    mem.write32(24, 0x24040009); // ADDIU r4, r0, 9 (delay slot, executed)
    mem.write32(28, 0x24050007); // ADDIU r5, r0, 7
    for (int i = 0; i < 7; ++i) {
        auto r = ee.step();
        CHECK(r.ok, "EE step ok");
    }
    CHECK(ee.regs().gpr[1] == 0x12345678, "LUI/ORI result");
    CHECK(ee.regs().gpr[2] == 0x12345679, "ADDIU result");
    CHECK(mem.read32(0x100) == 0x12345679, "SW stored value");
    CHECK(ee.regs().gpr[3] == 0x12345679, "LW loaded value");
    CHECK(ee.regs().gpr[4] == 9, "BEQ delay slot executed");
    CHECK(ee.regs().gpr[5] == 7, "Instruction after branch executed");
}

static void write_u16le(std::vector<uint8_t>& b, size_t o, uint16_t v){ b[o]=v&0xFF; b[o+1]=(v>>8)&0xFF; }
static void write_u32le(std::vector<uint8_t>& b, size_t o, uint32_t v){ b[o]=v&0xFF; b[o+1]=(v>>8)&0xFF; b[o+2]=(v>>16)&0xFF; b[o+3]=(v>>24)&0xFF; }


static void test_ee_interpreter_jal_and_bytes() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0);
    mem.write32(0, 0x0C000004);  // JAL 0x10
    mem.write32(4, 0x24010001);  // delay slot: ADDIU r1,r0,1 (must execute)
    mem.write32(0x10, 0x24020005); // ADDIU r2,r0,5
    mem.write32(0x14, 0xA0020100); // SB r2,0x100(r0)
    mem.write32(0x18, 0x80030100); // LB r3,0x100(r0)
    auto r0 = ee.step(); CHECK(r0.ok && r0.branched, "JAL branches");
    CHECK(ee.regs().gpr[31] == 8, "JAL sets RA");
    CHECK(ee.regs().gpr[1] == 1, "JAL delay slot executed");
    CHECK(ee.regs().pc == 0x10, "JAL lands at target after delay slot");
    auto r1 = ee.step(); CHECK(r1.ok, "step after jump ok");
    auto r2 = ee.step(); CHECK(r2.ok, "SB step ok");
    auto r3 = ee.step(); CHECK(r3.ok, "LB step ok");
    CHECK(mem.read8(0x100) == 5, "SB stored byte");
    CHECK(ee.regs().gpr[3] == 5, "LB loaded byte");
}

static void test_ee_delay_slot_basic() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0);
    // BEQ r0,r0,+2 (skip over next instruction) ; delay slot sets r1=7
    // encoding: BEQ rs=0 rt=0 off=2 -> 0x10000002
    mem.write32(0, 0x10000002); // BEQ to pc+4 + 2*4 = 12 (0x0C)
    mem.write32(4, 0x24010007); // delay slot: ADDIU r1,r0,7
    mem.write32(8, 0x24020063); // should be skipped: ADDIU r2,r0,99
    mem.write32(12, 0x24030005); // target: ADDIU r3,r0,5
    auto r = ee.step();
    CHECK(r.ok && r.branched, "BEQ taken");
    CHECK(ee.regs().gpr[1] == 7, "delay slot executed");
    CHECK(ee.regs().gpr[2] == 0, "skipped instruction not executed");
    CHECK(ee.regs().pc == 12, "PC at branch target");
    auto r2 = ee.step();
    CHECK(r2.ok, "step at target ok");
    CHECK(ee.regs().gpr[3] == 5, "target instruction executed");
}

static void test_ee_delay_slot_not_taken() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0);
    // BNE r0,r0,+2 (not taken) ; delay slot still executes
    mem.write32(0, 0x14000002); // BNE r0,r0, +2
    mem.write32(4, 0x24010009); // delay slot: ADDIU r1,r0,9
    mem.write32(8, 0x24020002); // next sequential: ADDIU r2,r0,2
    auto r = ee.step();
    CHECK(r.ok && !r.branched, "BNE not taken reports not branched");
    CHECK(ee.regs().gpr[1] == 9, "delay slot executed even when not taken");
    CHECK(ee.regs().pc == 8, "PC falls through to pc+8");
    auto r2 = ee.step();
    CHECK(r2.ok, "next step ok");
    CHECK(ee.regs().gpr[2] == 2, "fallthrough instruction executed");
}

static void test_ee_interpreter_more_ops() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0);
    // r1 = 10, r2 = 3
    mem.write32(0, 0x2401000A);  // ADDIU r1,r0,10
    mem.write32(4, 0x24020003);  // ADDIU r2,r0,3
    mem.write32(8, 0x00221823);  // SUBU r3,r1,r2  => 7
    mem.write32(12,0x00222026);  // XOR r4,r1,r2
    mem.write32(16,0x0022282A);  // SLT r5,r1,r2 => 0
    mem.write32(20,0x0041302B);  // SLTU r6,r2,r1 => 1
    mem.write32(24,0x00220019);  // MULTU r1,r2 (lo=30)
    mem.write32(28,0x00003812);  // MFLO r7
    mem.write32(32,0x0022001B);  // DIVU r1,r2 (lo=3 hi=1)
    mem.write32(36,0x00004012);  // MFLO r8
    mem.write32(40,0x00004810);  // MFHI r9
    mem.write32(44,0x284A000B);  // SLTI r10,r2,11 =>1
    mem.write32(48,0x304B00FF);  // ANDI r11,r2,0xFF =>3
    for (int i=0;i<13;i++) { auto r=ee.step(); CHECK(r.ok, "EE more ops step ok"); }
    CHECK(ee.regs().gpr[3] == 7, "SUBU result");
    CHECK(ee.regs().gpr[5] == 0, "SLT result");
    CHECK(ee.regs().gpr[6] == 1, "SLTU result");
    CHECK(ee.regs().gpr[7] == 30, "MULTU/MFLO result");
    CHECK(ee.regs().gpr[8] == 3, "DIVU/MFLO result");
    CHECK(ee.regs().gpr[9] == 1, "DIVU/MFHI result");
    CHECK(ee.regs().gpr[10] == 1, "SLTI result");
    CHECK(ee.regs().gpr[11] == 3, "ANDI result");
}

static void test_ee_exception_syscall_bev_vector() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0x100);
    CHECK((ee.regs().cop0[12] & 0x00400000u) != 0, "reset Status has BEV set");
    ee.regs().cop0[12] |= 0x1u; // IE=1
    mem.write32(0x100, 0x0000000C); // SYSCALL
    auto r = ee.step();
    CHECK(r.ok && r.exceptionTaken && r.exceptionCode == 8, "SYSCALL raises exception code 8");
    CHECK(ee.regs().pc == 0xBFC00180, "SYSCALL vectors to 0xBFC00180 with BEV set");
    CHECK(ee.regs().cop0[14] == 0x100, "EPC records SYSCALL address");
    CHECK(((ee.regs().cop0[13] >> 2) & 0x1F) == 8, "Cause.ExcCode = SYSCALL");
    CHECK((ee.regs().cop0[13] & 0x80000000u) == 0, "Cause.BD clear for non-delay-slot exception");
    CHECK((ee.regs().cop0[12] & 0x3u) == 0x2u, "EXL set and IE cleared on exception");
    CHECK((ee.regs().cop0[12] & 0x10000u) != 0, "EIE saved from IE on exception");
}

static void test_ee_exception_ram_vector_without_bev() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0x200);
    ee.regs().cop0[12] &= ~0x00400000u; // BEV=0
    mem.write32(0x200, 0x0000000D); // BREAK
    auto r = ee.step();
    CHECK(r.ok && r.exceptionTaken && r.exceptionCode == 9, "BREAK raises exception code 9");
    CHECK(ee.regs().pc == 0x80000180, "BREAK vectors to 0x80000180 without BEV");
    CHECK(ee.regs().cop0[14] == 0x200, "EPC records BREAK address");
}

static void test_ee_exception_in_delay_slot_sets_bd() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0);
    ee.regs().cop0[12] |= 0x1u;
    mem.write32(0, 0x10000001); // BEQ r0,r0,+1
    mem.write32(4, 0x0000000C); // SYSCALL in delay slot
    auto r = ee.step();
    CHECK(r.ok && r.exceptionTaken, "delay-slot SYSCALL raises exception");
    CHECK(ee.regs().cop0[14] == 0, "EPC points at branch for delay-slot exception");
    CHECK((ee.regs().cop0[13] & 0x80000000u) != 0, "Cause.BD set for delay-slot exception");
    CHECK(ee.regs().pc == 0xBFC00180, "delay-slot exception vectors to handler");
}

static void test_ee_eret_restores_status() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0x100);
    ee.regs().cop0[12] = 0x00000002u | 0x00010000u; // EXL=1, EIE=1, IE=0
    ee.regs().cop0[14] = 0x00000400; // EPC
    mem.write32(0x100, 0x42000018); // ERET
    mem.write32(0x104, 0x00000000); // delay slot NOP
    auto r = ee.step();
    CHECK(r.ok && r.branched, "ERET branches");
    CHECK(ee.regs().pc == 0x400, "ERET returns to EPC");
    CHECK((ee.regs().cop0[12] & 0x2u) == 0, "ERET clears EXL");
    CHECK((ee.regs().cop0[12] & 0x1u) == 1, "ERET restores IE from EIE");
}

static void test_ee_unimplemented_raises_ri() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0x80);
    mem.write32(0x80, 0xFC000000); // opcode 0x3F (unimplemented)
    auto r = ee.step();
    CHECK(r.ok && r.exceptionTaken && r.exceptionCode == 10, "unimplemented opcode raises Reserved Instruction");
    CHECK(ee.regs().pc == 0xBFC00180, "RI exception vectors to handler");
    CHECK(ee.regs().cop0[14] == 0x80, "RI exception records EPC");
}

static void test_intc_raise_mask_ack() {
    retrops2::sched::InterruptController intc;
    intc.reset();
    intc.raise(static_cast<uint32_t>(retrops2::sched::IntcLine::Timer0));
    CHECK((intc.status() & (1u << 9)) != 0, "INTC raise sets status bit");
    CHECK(intc.pending() == 0, "INTC pending is zero while masked");
    intc.setMask(1u << 9);
    CHECK(intc.pending() == (1u << 9), "INTC pending = status & mask");
    CHECK(intc.isPending(9), "INTC isPending for unmasked raised line");
    intc.acknowledge(9);
    CHECK(intc.pending() == 0, "INTC acknowledge clears the line");
    intc.raise(40);
    CHECK(intc.status() == 0, "INTC ignores out-of-range line");
}

static void test_intc_line_names_and_status_text() {
    using retrops2::sched::IntcLine;
    CHECK(std::strcmp(retrops2::sched::intcLineName(0), "GS") == 0, "INTC line 0 named GS");
    CHECK(std::strcmp(retrops2::sched::intcLineName(2), "VBLANK_START") == 0, "INTC line 2 named VBLANK_START");
    CHECK(std::strcmp(retrops2::sched::intcLineName(3), "VBLANK_END") == 0, "INTC line 3 named VBLANK_END");
    CHECK(std::strcmp(retrops2::sched::intcLineName(9), "TIMER0") == 0, "INTC line 9 named TIMER0");
    CHECK(std::strcmp(retrops2::sched::intcLineName(14), "VU0_WATCHDOG") == 0, "INTC line 14 named VU0_WATCHDOG");
    CHECK(std::strcmp(retrops2::sched::intcLineName(15), "RESERVED15") == 0, "INTC line 15 is reserved");
    CHECK(std::strcmp(retrops2::sched::intcLineName(16), "Invalid") == 0, "INTC line >= 16 is Invalid");

    retrops2::system::Emulator emu;
    CHECK(emu.init(), "emulator init for INTC status text");
    CHECK(emu.intcStatusText().find("intc_lines=none") != std::string::npos, "intcStatusText reports no pending lines");
    emu.intcRaise(static_cast<uint32_t>(IntcLine::VBlankStart));
    emu.intcRaise(static_cast<uint32_t>(IntcLine::Timer0));
    emu.intcRaise(static_cast<uint32_t>(IntcLine::Gs)); // raised but masked
    CHECK(emu.intcStatusText().find("intc_lines=none") != std::string::npos, "masked lines are not listed as pending");
    emu.intcSetMask((1u << 0) | (1u << 2) | (1u << 9));
    std::string st = emu.intcStatusText();
    CHECK(st.find("intc_status=0x0205") != std::string::npos && st.find("intc_mask=0x0205") != std::string::npos,
        "intcStatusText keeps hex status/mask header");
    CHECK(st.find("intc_lines=GS,VBLANK_START,TIMER0") != std::string::npos,
        "intcStatusText lists pending line names in bit order");
    CHECK(emu.schedulerStatusText().find("intc_lines=GS,VBLANK_START,TIMER0") != std::string::npos,
        "schedulerStatusText includes decoded INTC line names");
    emu.intcAcknowledge(static_cast<uint32_t>(IntcLine::Timer0));
    CHECK(emu.intcStatusText().find("intc_lines=GS,VBLANK_START") != std::string::npos,
        "acknowledging Timer0 removes it from pending line names");
}

static void test_vblank_source_frame_events() {
    using retrops2::sched::IntcLine;
    using retrops2::sched::VBlankSource;
    const uint16_t startBit = static_cast<uint16_t>(1u << static_cast<uint32_t>(IntcLine::VBlankStart));
    const uint16_t endBit = static_cast<uint16_t>(1u << static_cast<uint32_t>(IntcLine::VBlankEnd));
    retrops2::sched::InterruptController intc;
    VBlankSource vb;
    intc.reset(); vb.reset();
    CHECK(!vb.enabled(), "VBlank source disabled by default");
    CHECK(vb.tick(100000, intc) == 0 && intc.status() == 0, "disabled VBlank source raises no INTC lines");

    vb.setFrameCycles(2048);
    vb.setEndDelayCycles(128);
    vb.setEnabled(true);
    CHECK(vb.frameCycles() == 2048 && vb.endDelayCycles() == 128, "VBlank period and end delay configured");
    intc.setMask(static_cast<uint16_t>(startBit | endBit));

    CHECK(vb.tick(127, intc) == 0 && intc.status() == 0, "VBlankEnd not raised before end delay");
    CHECK(vb.tick(1, intc) == 0 && intc.pending() == endBit, "VBlankEnd raised at end delay");
    CHECK(vb.tick(1919, intc) == 0 && intc.pending() == endBit, "VBlankStart not raised before frame end");
    CHECK(vb.tick(1, intc) == 1 && (intc.pending() & startBit) != 0, "VBlankStart raised at frame boundary");
    CHECK(vb.frameCount() == 1 && vb.cyclesIntoFrame() == 0, "VBlank frame count increments and phase wraps");
    CHECK(vb.tick(2 * 2048, intc) == 2 && vb.frameCount() == 3, "multi-frame tick raises one start per frame");
    CHECK((intc.pending() & (startBit | endBit)) == (startBit | endBit), "both VBlank lines pending after multi-frame tick");

    vb.setEndDelayCycles(2000);
    vb.setFrameCycles(1);
    CHECK(vb.frameCycles() == VBlankSource::kMinFrameCycles, "frame period clamped to minimum");
    CHECK(vb.endDelayCycles() == VBlankSource::kMinFrameCycles - 1, "end delay adjusted below frame period");
    vb.setFrameCycles(1ull << 40);
    CHECK(vb.frameCycles() == VBlankSource::kMaxFrameCycles, "frame period clamped to maximum");
    vb.setEndDelayCycles(0);
    CHECK(vb.endDelayCycles() == 1, "end delay clamped to at least one cycle");
    vb.setEndDelayCycles(1ull << 40);
    CHECK(vb.endDelayCycles() == vb.frameCycles() - 1, "end delay clamped below frame period");

    vb.reset();
    CHECK(vb.frameCount() == 0 && vb.cyclesIntoFrame() == 0, "VBlank reset clears counters");
    CHECK(vb.enabled() && vb.frameCycles() == VBlankSource::kMaxFrameCycles, "VBlank reset preserves configuration");
    CHECK(vb.statusText().find("frame_cycles=") != std::string::npos, "VBlank statusText reports configuration");
}

static void test_timers_raise_intc_line() {
    retrops2::sched::InterruptController intc;
    retrops2::sched::Timers timers;
    intc.reset(); timers.reset();
    const uint32_t mode = retrops2::sched::TimerEnabled | retrops2::sched::TimerIrqOnTarget | retrops2::sched::TimerResetOnTarget;
    CHECK(timers.configure(0, 100, mode), "timer 0 configure ok");
    CHECK(!timers.configure(5, 100, mode), "timer out-of-range configure rejected");
    intc.setMask(1u << 9);
    timers.tick(99, intc);
    CHECK(timers.count(0) == 99, "timer counts EE cycles");
    CHECK(!timers.targetReached(0) && intc.pending() == 0, "timer not fired before compare");
    timers.tick(1, intc);
    CHECK(timers.targetReached(0), "timer target flag set at compare");
    CHECK(intc.isPending(9), "timer 0 raises INTC line 9");
    CHECK(timers.count(0) == 0, "timer resets counter on target");
    timers.acknowledge(0);
    CHECK(!timers.targetReached(0), "timer acknowledge clears target flag");
}

static void test_ee_takes_interrupt() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0x300);
    ee.regs().cop0[12] = 0x00000101u; // IE=1, IM0=1, EXL=0, ERL=0, BEV=0
    mem.write32(0x300, 0x24010001); // ADDIU r1,r0,1
    ee.setInterruptPending(0x01); // IP0 pending
    auto r = ee.step();
    CHECK(r.ok && r.exceptionTaken && r.exceptionCode == 0, "interrupt taken with ExcCode 0");
    CHECK(ee.regs().pc == 0x80000180, "interrupt vectors to 0x80000180");
    CHECK(ee.regs().cop0[14] == 0x300, "interrupt records EPC");
    CHECK(ee.regs().gpr[1] == 0, "instruction not executed when interrupt is taken");
    CHECK((ee.regs().cop0[12] & 0x2u) != 0, "interrupt sets EXL");
    CHECK((ee.regs().cop0[12] & 0x1u) == 0, "interrupt clears IE");
}

static void test_ee_ignores_masked_interrupt() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0x300);
    ee.regs().cop0[12] = 0x00000101u; // IE=1, IM0=1
    mem.write32(0x300, 0x24010005); // ADDIU r1,r0,5
    ee.setInterruptPending(0x02); // IP1 pending, but IM1=0
    auto r = ee.step();
    CHECK(r.ok && !r.exceptionTaken, "masked pending line does not interrupt");
    CHECK(ee.regs().gpr[1] == 5 && ee.regs().pc == 0x304, "instruction executes normally when masked");

    // Pending + unmasked but EXL=1 -> no interrupt.
    ee.reset(0x300);
    ee.regs().cop0[12] = 0x00000103u; // IE=1, IM0=1, EXL=1
    mem.write32(0x300, 0x24010007);
    ee.setInterruptPending(0x01);
    auto r2 = ee.step();
    CHECK(r2.ok && !r2.exceptionTaken, "EXL blocks interrupt delivery");
    CHECK(ee.regs().gpr[1] == 7, "instruction executes while EXL=1");
}

static void test_emulator_timer_interrupt_flow() {
    // ELF: set COP0 Status (IE + IM0), then loop forever: BEQ r0,r0,-1 ; NOP
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,16); write_u32le(elf,ph+20,16);
    write_u32le(elf, 0x80, 0x24010101); // ADDIU r1,r0,0x0101  (IE=1, IM0=1)
    write_u32le(elf, 0x84, 0x40816000); // MTC0 r1, Status
    write_u32le(elf, 0x88, 0x1000FFFF); // BEQ r0,r0,-1 (loop to self)
    write_u32le(elf, 0x8C, 0x00000000); // NOP (delay slot)
    const char* path = "tmp_timer_flow.elf";
    {
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size());
    }
    retrops2::system::Emulator emu;
    CHECK(emu.init(), "emulator init ok");
    CHECK(emu.loadElf(path), "emulator loads timer-flow ELF");
    std::remove(path);
    const uint32_t mode = retrops2::sched::TimerEnabled | retrops2::sched::TimerIrqOnTarget | retrops2::sched::TimerResetOnTarget;
    CHECK(emu.configureEeTimer(0, 5, mode), "emulator timer 0 configured");
    emu.intcSetMask(1u << 9); // unmask timer 0 line
    int done = emu.stepEE(5);
    CHECK(done == 5, "emulator steps 5 instructions");
    CHECK((emu.intcStatus() & (1u << 9)) != 0, "timer raised INTC line 9 during emulator stepping");
    CHECK(emu.eePc() == 0x80000180u, "emulator delivered interrupt to vector");
    CHECK(emu.eeCop0(14) == 0x00100008u, "interrupt EPC points at loop branch");
    CHECK(((emu.eeCop0(13) >> 2) & 0x1Fu) == 0, "Cause.ExcCode is interrupt (0)");
    CHECK(emu.status().state != retrops2::system::EmulatorState::Error, "emulator state not error after interrupt");
}

static void test_elf_loader_loads_pt_load() {
    // Minimal ELF32 LE MIPS with one PT_LOAD segment.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; // 32-bit
    elf[5]=1; // little endian
    elf[6]=1; // version
    write_u16le(elf, 16, 2);   // e_type ET_EXEC
    write_u16le(elf, 18, 8);   // e_machine EM_MIPS
    write_u32le(elf, 20, 1);   // e_version
    write_u32le(elf, 24, 0x00100000); // entry
    write_u32le(elf, 28, 0x34); // e_phoff
    write_u16le(elf, 40, 52);  // e_ehsize
    write_u16le(elf, 42, 32);  // e_phentsize
    write_u16le(elf, 44, 1);   // e_phnum
    // Program header at 0x34
    size_t ph = 0x34;
    write_u32le(elf, ph + 0, 1); // PT_LOAD
    write_u32le(elf, ph + 4, 0x80); // p_offset
    write_u32le(elf, ph + 8, 0x00100000); // p_vaddr
    write_u32le(elf, ph + 12, 0x00100000); // p_paddr
    write_u32le(elf, ph + 16, 8); // p_filesz
    write_u32le(elf, ph + 20, 12); // p_memsz (includes BSS)
    // Segment data at 0x80
    elf[0x80] = 0x11; elf[0x81]=0x22; elf[0x82]=0x33; elf[0x83]=0x44;
    elf[0x84] = 0x55; elf[0x85]=0x66; elf[0x86]=0x77; elf[0x87]=0x88;

    retrops2::memory::Memory mem;
    auto r = retrops2::loader::loadElf32IntoMemory(elf.data(), elf.size(), mem);
    CHECK(r.success, "ELF loader loads minimal PT_LOAD");
    CHECK(r.entryPoint == 0x00100000, "ELF entry point parsed");
    CHECK(mem.read32(0x00100000) == 0x44332211, "ELF bytes loaded to memory");
    CHECK(mem.read32(0x00100004) == 0x88776655, "ELF bytes loaded to memory (2)");
    CHECK(mem.read32(0x00100008) == 0x00000000, "ELF BSS zeroed");
}

static void test_ee_runs_elf_entry_instructions() {
    // ELF with code: ADDIU r1,r0,5; ADDIU r2,r0,7; ADDU r3,r1,r2; NOP
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,16); write_u32le(elf,ph+20,16);
    auto put32=[&](size_t o,uint32_t v){ elf[o]=v&0xFF; elf[o+1]=(v>>8)&0xFF; elf[o+2]=(v>>16)&0xFF; elf[o+3]=(v>>24)&0xFF; };
    put32(0x80, 0x24010005); // ADDIU r1,r0,5
    put32(0x84, 0x24020007); // ADDIU r2,r0,7
    put32(0x88, 0x00221821); // ADDU r3,r1,r2
    put32(0x8C, 0x00000000); // NOP

    retrops2::memory::Memory mem;
    auto r = retrops2::loader::loadElf32IntoMemory(elf.data(), elf.size(), mem);
    CHECK(r.success, "ELF for execution loads");
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(r.entryPoint);
    for(int i=0;i<4;i++){ auto s=ee.step(); CHECK(s.ok, "EE executes ELF instruction"); }
    CHECK(ee.regs().gpr[1]==5, "ELF code sets r1");
    CHECK(ee.regs().gpr[2]==7, "ELF code sets r2");
    CHECK(ee.regs().gpr[3]==12, "ELF code computes r3");
}

static void test_mmio_logging_records_unmapped_access() {
    retrops2::memory::Memory mem;
    mem.setMmioLogging(true);
    mem.setDebugPc(0xBFC00000u);
    // Known MMIO stub read/write should be logged as known.
    (void)mem.read32(0x1000F000u);
    mem.write32(0x1000F010u, 0x12345678u);
    // Mapped RAM should not be logged.
    mem.write32(0x00001000u, 0x99u);
    (void)mem.read32(0x00001000u);

    CHECK(mem.mmioLog().size() == 2, "MMIO log records only unmapped/MMIO accesses");
    if (mem.mmioLog().size() >= 2) {
        const auto& r = mem.mmioLog()[0];
        const auto& w = mem.mmioLog()[1];
        CHECK(!r.write && r.address == 0x1000F000u && r.size == 4 && r.pc == 0xBFC00000u && r.known, "MMIO log captures known MMIO read");
        CHECK(w.write && w.address == 0x1000F010u && w.value == 0x12345678u && w.size == 4 && w.known, "MMIO log captures known MMIO write");
    }
    CHECK(mem.mmioLogDropped() == 0, "MMIO log drop count is zero");

    // Known MMIO stub retains written value (simple register-file behavior).
    mem.setMmioLogging(false);
    CHECK(mem.read32(0x1000F010u) == 0x12345678u, "MMIO stub retains written value");

    // Unknown unmapped address returns 0 and is logged as unknown.
    mem.clearMmioLog();
    mem.setMmioLogging(true);
    (void)mem.read32(0xDEADB000u);
    CHECK(mem.mmioLog().size() == 1 && mem.mmioLog()[0].known == false, "Unknown unmapped access logged as unknown");

    mem.clearMmioLog();
    CHECK(mem.mmioLog().empty(), "MMIO log clear works");
    mem.setMmioLogging(false);
    mem.write32(0x1000F020u, 1);
    CHECK(mem.mmioLog().empty(), "MMIO logging disabled does not record");
}

static void test_memory_intc_mmio_handler() {
    retrops2::memory::Memory mem;
    retrops2::sched::InterruptController intc;
    struct Handler : retrops2::memory::IMmioHandler {
        retrops2::sched::InterruptController& intc;
        explicit Handler(retrops2::sched::InterruptController& i) : intc(i) {}
        bool mmioRead(uint32_t phys, uint32_t& value) override {
            if (phys == 0x1000F000u) { value = intc.status(); return true; }
            if (phys == 0x1000F010u) { value = intc.mask(); return true; }
            return false;
        }
        bool mmioWrite(uint32_t phys, uint32_t value) override {
            if (phys == 0x1000F000u) { intc.acknowledgeMask(static_cast<uint16_t>(value & 0xFFFFu)); return true; }
            if (phys == 0x1000F010u) { intc.toggleMask(static_cast<uint16_t>(value & 0xFFFFu)); return true; }
            return false;
        }
    } handler(intc);
    mem.setMmioHandler(&handler);

    // MASK toggle via MMIO write.
    mem.write32(0x1000F010u, (1u << 9));
    CHECK(mem.read32(0x1000F010u) == (1u << 9), "INTC MMIO mask toggle sets bit");
    CHECK(intc.mask() == (1u << 9), "INTC controller mask updated by MMIO write");
    mem.write32(0x1000F010u, (1u << 9) | (1u << 10));
    CHECK(intc.mask() == (1u << 10), "INTC MMIO mask toggle flips bits");

    // STAT read + write-1-to-clear acknowledge.
    intc.raise(static_cast<uint32_t>(retrops2::sched::IntcLine::Timer0)); // line 9
    intc.raise(static_cast<uint32_t>(retrops2::sched::IntcLine::Timer1)); // line 10
    CHECK(mem.read32(0x1000F000u) == ((1u << 9) | (1u << 10)), "INTC MMIO status read reflects raised lines");
    mem.write32(0x1000F000u, (1u << 9));
    CHECK(intc.status() == (1u << 10), "INTC MMIO status write acknowledges selected bit");
    CHECK(mem.read32(0x1000F000u) == (1u << 10), "INTC MMIO status read after acknowledge");
}

static void test_timer_prescaler_and_status_flags() {
    retrops2::sched::Timers timers;
    retrops2::sched::InterruptController intc;
    timers.reset(); intc.reset();
    intc.setMask(1u << 9);
    // CLKS=1 => 1/16 prescaler; CUE|ZRET|CMPE enabled.
    const uint32_t mode = (1u << 2) | (1u << 6) | (1u << 7) | (1u << 8);
    CHECK(timers.configure(0, 10, mode), "timer prescaler configure ok");
    timers.tick(15, intc);
    CHECK(timers.count(0) == 0 && intc.pending() == 0, "prescaler accumulates fractional cycles");
    timers.tick(1, intc);
    CHECK(timers.count(0) == 1, "prescaler increments every 16 EE cycles");
    timers.tick(16 * 8, intc);
    CHECK(timers.count(0) == 9 && !intc.isPending(9), "prescaler approaches compare without early IRQ");
    timers.tick(16, intc);
    CHECK(timers.targetReached(0) && intc.isPending(9), "prescaled compare raises INTC line");
    CHECK(timers.count(0) == 0, "ZRET resets counter after prescaled compare");
    uint32_t v = 0;
    CHECK(timers.mmioRead(0x10000010u, v) && (v & (1u << 11)) != 0, "MODE readback reports CMPE flag");
    intc.acknowledgeMask(1u << 9);
    // Without ZRET, IRQ must not re-fire every subsequent tick while above compare.
    CHECK(timers.mmioWrite(0x10000010u, (1u << 2) | (1u << 7) | (1u << 8)), "MODE write clears flags");
    CHECK(timers.mmioRead(0x10000010u, v) && (v & (1u << 11)) == 0, "MODE write clears CMPE readback");
    CHECK(timers.mmioWrite(0x10000020u, 50), "COMP write for free-run check");
    timers.tick(16 * 60, intc);
    CHECK(intc.isPending(9), "free-running compare crossing raises IRQ once");
    intc.acknowledgeMask(1u << 9);
    timers.tick(16 * 10, intc);
    CHECK(!intc.isPending(9), "free-running timer does not spam IRQ past compare");
}

static void test_timer_mmio_regs() {
    retrops2::sched::Timers timers;
    retrops2::sched::InterruptController intc;
    timers.reset(); intc.reset();
    intc.setMask(1u << 9);
    uint32_t v = 0;
    CHECK(timers.mmioWrite(0x10000020u, 100), "T0 COMP MMIO write handled");
    CHECK(timers.mmioWrite(0x10000010u, (1u<<7) | (1u<<6) | (1u<<8)), "T0 MODE MMIO write handled (CUE|ZRET|CMPE)");
    CHECK(timers.mmioRead(0x10000020u, v) && v == 100, "T0 COMP MMIO readback");
    CHECK(timers.mmioRead(0x10000010u, v) && v == ((1u<<7)|(1u<<6)|(1u<<8)), "T0 MODE MMIO readback");
    CHECK(timers.mmioWrite(0x10000000u, 5), "T0 COUNT MMIO write handled");
    CHECK(timers.mmioRead(0x10000000u, v) && v == 5, "T0 COUNT MMIO readback");
    timers.tick(94, intc);
    CHECK(timers.count(0) == 99, "T0 ticks after MMIO setup");
    timers.tick(1, intc);
    CHECK(intc.isPending(9), "T0 MMIO-configured timer raises INTC line");
    // T3 not modeled by this simplified timer block (should fall back to stub).
    CHECK(!timers.mmioWrite(0x10001800u, 1), "T3 MMIO not handled by 3-channel model");
}

static void test_ee_sync_cache_pref_noop() {
    retrops2::memory::Memory mem;
    retrops2::ee::EEInterpreter ee(mem);
    ee.reset(0);
    mem.write32(0, 0x0000000F); // SYNC
    mem.write32(4, 0xBC000000); // CACHE 0,0(r0) (no-op stub)
    mem.write32(8, 0xCC000000); // PREF 0,0(r0)  (no-op stub)
    auto r1 = ee.step(); CHECK(r1.ok && !r1.exceptionTaken, "SYNC is accepted as no-op");
    auto r2 = ee.step(); CHECK(r2.ok && !r2.exceptionTaken, "CACHE is accepted as no-op");
    auto r3 = ee.step(); CHECK(r3.ok && !r3.exceptionTaken, "PREF is accepted as no-op");
    CHECK(ee.regs().pc == 12, "PC advances past SYNC/CACHE/PREF");
}

static void test_emulator_mmio_log_names() {
    retrops2::system::Emulator emu;
    CHECK(emu.init(), "emulator init for MMIO log names");
    emu.setMmioLogging(true);
    // Trigger INTC MMIO access via ELF: read INTC_MASK.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,12); write_u32le(elf,ph+20,12);
    write_u32le(elf,0x80,0x3C011000); // LUI r1,0x1000
    write_u32le(elf,0x84,0x3421F010); // ORI r1,r1,0xF010
    write_u32le(elf,0x88,0x8C220000); // LW r2,0(r1)
    const char* path = "tmp_mmio_name.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    CHECK(emu.loadElf(path), "emulator loads MMIO name ELF");
    std::remove(path);
    emu.stepEE(3);
    std::string log = emu.mmioLogText(16);
    CHECK(log.find("INTC_MASK") != std::string::npos, "MMIO log includes INTC_MASK name");

    // DMA channel register name formatting (read 0x10009000 -> DMA1_CHCR)
    retrops2::system::Emulator emu2;
    CHECK(emu2.init(), "emulator init for DMA name");
    emu2.setMmioLogging(true);
    std::vector<uint8_t> elf2(0x100, 0);
    elf2[0]=0x7F; elf2[1]='E'; elf2[2]='L'; elf2[3]='F';
    elf2[4]=1; elf2[5]=1; elf2[6]=1;
    write_u16le(elf2,16,2); write_u16le(elf2,18,8); write_u32le(elf2,20,1);
    write_u32le(elf2,24,0x00100000); write_u32le(elf2,28,0x34);
    write_u16le(elf2,40,52); write_u16le(elf2,42,32); write_u16le(elf2,44,1);
    size_t ph2=0x34;
    write_u32le(elf2,ph2+0,1); write_u32le(elf2,ph2+4,0x80); write_u32le(elf2,ph2+8,0x00100000);
    write_u32le(elf2,ph2+12,0x00100000); write_u32le(elf2,ph2+16,12); write_u32le(elf2,ph2+20,12);
    write_u32le(elf2,0x80,0x3C011000); // LUI r1,0x1000
    write_u32le(elf2,0x84,0x34219000); // ORI r1,r1,0x9000
    write_u32le(elf2,0x88,0x8C220000); // LW r2,0(r1)
    const char* path2 = "tmp_mmio_name2.elf";
    { std::ofstream f(path2, std::ios::binary); f.write(reinterpret_cast<const char*>(elf2.data()), (std::streamsize)elf2.size()); }
    CHECK(emu2.loadElf(path2), "emulator loads DMA MMIO name ELF");
    std::remove(path2);
    emu2.stepEE(3);
    std::string log2 = emu2.mmioLogText(16);
    CHECK(log2.find("DMA1_CHCR") != std::string::npos, "MMIO log includes DMA channel name");
}

static void test_emulator_known_mmio_filter() {
    // One known MMIO read (INTC_STAT) and one unknown/unmapped read (0xDEADBEEF).
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,28); write_u32le(elf,ph+20,28);
    write_u32le(elf,0x80,0x3C011000); // LUI r1,0x1000
    write_u32le(elf,0x84,0x3421F000); // ORI r1,r1,0xF000 -> 0x1000F000
    write_u32le(elf,0x88,0x8C230000); // LW r3,0(r1)  -> known INTC_STAT
    write_u32le(elf,0x8C,0x3C02DEAD); // LUI r2,0xDEAD
    write_u32le(elf,0x90,0x3442BEEF); // ORI r2,r2,0xBEEF -> 0xDEADBEEF
    write_u32le(elf,0x94,0x8C440000); // LW r4,0(r2)  -> unknown MMIO
    write_u32le(elf,0x98,0x00000000); // NOP
    const char* path = "tmp_mmio_filter.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init(), "known-MMIO filter emulator init");
    emu.setMmioLogging(true);
    emu.clearMmioLog();
    CHECK(emu.loadElf(path), "known-MMIO filter ELF loads");
    std::remove(path);
    emu.stepEE(6);

    CHECK(emu.mmioAccessCount() == 2, "known/unknown MMIO accesses both recorded");
    CHECK(emu.mmioUnknownCount() == 1, "unknown MMIO access counted separately");
    std::string stats = emu.mmioStatisticsText();
    CHECK(stats.find("mmio_count=2") != std::string::npos, "MMIO stats report total count");
    CHECK(stats.find("known=1") != std::string::npos, "MMIO stats report known count");
    CHECK(stats.find("unknown=1") != std::string::npos, "MMIO stats report unknown count");

    std::string all = emu.mmioLogText(16);
    CHECK(all.find("mmio_count=2 dropped=0") != std::string::npos, "default MMIO log header unchanged");
    CHECK(all.find("INTC_STAT") != std::string::npos, "default MMIO log includes known register");
    CHECK(all.find("0xDEADBEEF") != std::string::npos, "default MMIO log includes unknown address");

    std::string known = emu.mmioLogText(16, true);
    CHECK(known.find("known=1") != std::string::npos, "known-only log header reports known count");
    CHECK(known.find("INTC_STAT") != std::string::npos, "known-only log keeps named access");
    CHECK(known.find("DEADBEEF") == std::string::npos, "known-only log hides unknown access");
    CHECK(known.find("mmio_top:") != std::string::npos, "known-only log keeps top summary");
}

static void test_emulator_sif_dmac_mmio_stub() {
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,36); write_u32le(elf,ph+20,36);
    auto put32=[&](size_t o,uint32_t v){ write_u32le(elf,o,v); };
    put32(0x80, 0x3C011000); // LUI r1,0x1000
    put32(0x84, 0x3421F520); // ORI r1,r1,0xF520 (DMAC_ENABLER)
    put32(0x88, 0x8C220000); // LW r2,0(r1)
    put32(0x8C, 0x3C031000); // LUI r3,0x1000
    put32(0x90, 0x3463F200); // ORI r3,r3,0xF200 (SIF_MSMAIL)
    put32(0x94, 0x3C041234); // LUI r4,0x1234
    put32(0x98, 0x34845678); // ORI r4,r4,0x5678
    put32(0x9C, 0xAC640000); // SW r4,0(r3)
    put32(0xA0, 0x8C650000); // LW r5,0(r3)
    const char* path = "tmp_sif_dmac.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "emulator loads SIF/DMAC MMIO ELF");
    std::remove(path);
    emu.stepEE(9);
    CHECK(emu.eeReg(2) == 0x1201u, "DMAC_ENABLER default readable via MMIO stub");
    CHECK(emu.eeReg(5) == 0x12345678u, "SIF_MSMAIL MMIO readback works");
}

static void test_emulator_mmio_top_summary() {
    retrops2::system::Emulator emu;
    CHECK(emu.init(), "emulator init for MMIO top summary");
    emu.setMmioLogging(true);
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,20); write_u32le(elf,ph+20,20);
    // loop: read INTC_STAT twice then branch back (simple polling pattern)
    write_u32le(elf,0x80,0x3C011000); // LUI r1,0x1000
    write_u32le(elf,0x84,0x3421F000); // ORI r1,r1,0xF000
    write_u32le(elf,0x88,0x8C220000); // LW r2,0(r1)  (INTC_STAT)
    write_u32le(elf,0x8C,0x8C230000); // LW r3,0(r1)
    write_u32le(elf,0x90,0x08000422); // J 0x00100088
    const char* path = "tmp_mmio_top.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    CHECK(emu.loadElf(path), "emulator loads MMIO top ELF");
    std::remove(path);
    emu.stepEE(12); // executes setup + several poll iterations
    std::string log = emu.mmioLogText(8);
    CHECK(log.find("mmio_top:") != std::string::npos, "MMIO log includes top summary");
    CHECK(log.find("INTC_STAT") != std::string::npos, "MMIO top includes INTC_STAT name");
}

static void test_emulator_intc_mmio_wired() {
    // ELF writes INTC_MASK via MMIO then reads it back.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,32); write_u32le(elf,ph+20,32);
    auto put32=[&](size_t o,uint32_t v){ elf[o]=v&0xFF; elf[o+1]=(v>>8)&0xFF; elf[o+2]=(v>>16)&0xFF; elf[o+3]=(v>>24)&0xFF; };
    put32(0x80, 0x3C011000); // LUI r1,0x1000
    put32(0x84, 0x3421F010); // ORI r1,r1,0xF010
    put32(0x88, 0x24020200); // ADDIU r2,r0,0x200 (bit 9)
    put32(0x8C, 0xAC220000); // SW r2,0(r1)
    put32(0x90, 0x8C230000); // LW r3,0(r1)
    put32(0x94, 0x3C041000); // LUI r4,0x1000
    put32(0x98, 0x3484F000); // ORI r4,r4,0xF000
    put32(0x9C, 0x8C850000); // LW r5,0(r4)
    const char* path = "tmp_intc_mmio.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "emulator loads INTC MMIO ELF");
    std::remove(path);
    emu.stepEE(8);
    CHECK(emu.eeReg(3) == (1u << 9), "ELF reads INTC mask via MMIO");
    CHECK(emu.intcMask() == (1u << 9), "Emulator INTC mask reflects MMIO write");
    CHECK(emu.eeReg(5) == 0, "ELF reads INTC status via MMIO (initially zero)");
}

static void test_emulator_exception_does_not_poison_status() {
    // SYSCALL at entry, then NOP at handler (BEV vector 0xBFC00180).
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,8); write_u32le(elf,ph+20,8);
    // SYSCALL ; NOP (delay slot)
    write_u32le(elf, 0x80, 0x0000000C);
    write_u32le(elf, 0x84, 0x00000000);

    const char* path = "tmp_exc_status.elf";
    {
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size());
    }
    retrops2::system::Emulator emu;
    CHECK(emu.init(), "emulator init for exception-status test");
    CHECK(emu.loadElf(path), "emulator loads exception-status ELF");
    std::remove(path);

    int done = emu.stepEE(1);
    CHECK(done == 1, "stepEE executes SYSCALL step");
    CHECK(emu.status().state != retrops2::system::EmulatorState::Error, "SYSCALL exception does not set emulator Error state");
    CHECK(emu.status().lastError.empty(), "SYSCALL exception does not set lastError");
    CHECK(emu.eePc() == 0xBFC00180u, "SYSCALL vectors to BEV handler");
}

static void test_emulator_stop_on_exception() {
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,8); write_u32le(elf,ph+20,8);
    write_u32le(elf,0x80,0x0000000C); // SYSCALL
    write_u32le(elf,0x84,0x00000000); // NOP
    const char* path = "tmp_stop_exc.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "stop-on-exception ELF loads");
    std::remove(path);
    auto s = emu.runEEDiagnostic(100, 16, true);
    CHECK(s.stopReason == "exception stop", "run stops on exception when requested");
    CHECK(s.exceptions >= 1, "exception counted");
    CHECK(!s.stoppedOnError, "exception stop is not emulator error");
}

static void test_emulator_run_diagnostic_summary() {
    // ELF: ADDIU r1,r0,1 ; BEQ r0,r0,-1 ; NOP  (infinite loop)
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,12); write_u32le(elf,ph+20,12);
    write_u32le(elf, 0x80, 0x24010001); // ADDIU r1,r0,1
    write_u32le(elf, 0x84, 0x1000FFFF); // BEQ r0,r0,-1 (loop)
    write_u32le(elf, 0x88, 0x00000000); // NOP (delay slot)
    const char* path = "tmp_run_summary.elf";
    {
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size());
    }

    retrops2::system::Emulator emu;
    CHECK(emu.init(), "emulator init for run summary");
    CHECK(emu.loadElf(path), "emulator loads run-summary ELF");
    std::remove(path);

    auto s = emu.runEEDiagnostic(100, 16);
    CHECK(s.stepsExecuted == 100, "runEEDiagnostic executes requested step budget");
    CHECK(s.reachedLimit, "runEEDiagnostic reports step limit reached");
    CHECK(!s.stoppedOnError, "runEEDiagnostic no error on normal loop");
    CHECK(s.exceptions == 0, "runEEDiagnostic counts no exceptions for plain loop");
    CHECK(s.startPc == 0x00100000u, "runEEDiagnostic records start PC");
    CHECK(s.stopReason == "step limit reached", "runEEDiagnostic stop reason is limit");

    // runEEUntilError wrapper should return executed count.
    retrops2::system::Emulator emu2;
    CHECK(emu2.init() && emu2.loadElf("tmp_run_summary.elf") == false, "loading missing ELF fails cleanly");
    // Recreate for wrapper check.
    {
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size());
    }
    retrops2::system::Emulator emu3;
    CHECK(emu3.init() && emu3.loadElf(path), "emulator loads ELF for wrapper test");
    std::remove(path);
    int done = emu3.runEEUntilError(50);
    CHECK(done == 50, "runEEUntilError returns executed count");
    CHECK(emu3.lastRunSummary().reachedLimit, "runEEUntilError stores summary");
}

static void test_emulator_breakpoint_stops_run() {
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,16); write_u32le(elf,ph+20,16);
    write_u32le(elf,0x80,0x24010001); // ADDIU r1,r0,1
    write_u32le(elf,0x84,0x24020002); // ADDIU r2,r0,2
    write_u32le(elf,0x88,0x24030003); // ADDIU r3,r0,3 (breakpoint target)
    write_u32le(elf,0x8C,0x24040004); // ADDIU r4,r0,4
    const char* path = "tmp_bp.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "emulator loads breakpoint ELF");
    std::remove(path);
    emu.setBreakpoint(0x00100008u);
    auto s = emu.runEEDiagnostic(100, 16);
    CHECK(s.stopReason == "breakpoint hit", "run stops on breakpoint");
    CHECK(s.stepsExecuted == 2, "breakpoint stops before executing target PC");
    CHECK(emu.eePc() == 0x00100008u, "PC remains at breakpoint");
    CHECK(emu.eeReg(1) == 1 && emu.eeReg(2) == 2 && emu.eeReg(3) == 0, "instructions before breakpoint executed only");
}

static void test_emulator_multiple_breakpoints() {
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,16); write_u32le(elf,ph+20,16);
    write_u32le(elf,0x80,0x24010001); // r1=1
    write_u32le(elf,0x84,0x24020002); // r2=2
    write_u32le(elf,0x88,0x24030003); // r3=3
    write_u32le(elf,0x8C,0x24040004); // r4=4
    const char* path = "tmp_multi_bp.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "multi-breakpoint ELF loads");
    emu.addBreakpoint(0x00100004u);
    emu.addBreakpoint(0x00100008u);
    emu.addBreakpoint(0x00100004u); // duplicate ignored
    CHECK(emu.breakpointCount() == 2, "addBreakpoint ignores duplicates");
    CHECK(emu.breakpointPc() == 0x00100004u, "breakpointPc returns first entry");
    CHECK(emu.breakpointsText().find("bp=0x00100008") != std::string::npos, "breakpointsText lists all PCs");

    auto s1 = emu.runEEDiagnostic(100, 16);
    CHECK(s1.stopReason == "breakpoint hit" && s1.stepsExecuted == 1, "first run stops at lowest breakpoint");
    CHECK(emu.eePc() == 0x00100004u, "PC held at first breakpoint");

    CHECK(emu.removeBreakpoint(0x00100004u), "removeBreakpoint removes existing entry");
    CHECK(!emu.removeBreakpoint(0x001000DEADu), "removeBreakpoint reports missing entry");
    CHECK(emu.breakpointCount() == 1, "one breakpoint remains");

    CHECK(emu.loadElf(path), "multi-breakpoint ELF reloads for second run");
    auto s2 = emu.runEEDiagnostic(100, 16);
    CHECK(s2.stopReason == "breakpoint hit" && s2.stepsExecuted == 2, "second run stops at remaining breakpoint");
    CHECK(emu.eePc() == 0x00100008u, "PC held at second breakpoint");

    emu.setBreakpoint(0x0010000Cu);
    CHECK(emu.breakpointCount() == 1 && emu.breakpointPc() == 0x0010000Cu, "setBreakpoint replaces list");
    emu.clearBreakpoint();
    CHECK(!emu.hasBreakpoint() && emu.breakpointCount() == 0 && emu.breakpointPc() == 0, "clearBreakpoint removes all");
    std::remove(path);
}

static void test_emulator_elf_diagnostic_report_wrapper() {
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,8); write_u32le(elf,ph+20,8);
    write_u32le(elf,0x80,0x2402002A); // ADDIU v0,zero,42
    write_u32le(elf,0x84,0x0000000C); // SYSCALL
    const char* path = "tmp_elf_report.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    retrops2::system::Emulator emu;
    CHECK(emu.init(), "elf report wrapper init");
    std::string report = emu.runElfDiagnosticAndReport(path, 64, 8, 16);
    std::remove(path);
    CHECK(report.find("steps=") != std::string::npos, "elf report contains run summary");
    CHECK(report.find("pc=0x") != std::string::npos, "elf report contains cpu state");
    CHECK(report.find("mmio_top:") != std::string::npos, "elf report contains mmio top");
}

static void test_emulator_elf_report_stop_on_exception() {
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,8); write_u32le(elf,ph+20,8);
    write_u32le(elf,0x80,0x2402002A); // ADDIU v0,zero,42
    write_u32le(elf,0x84,0x0000000C); // SYSCALL
    const char* path = "tmp_elf_report_stop_exc.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    retrops2::system::Emulator emu;
    CHECK(emu.init(), "elf report stop-on-exception init");
    std::string report = emu.runElfDiagnosticAndReport(path, 64, 8, 16, true);
    std::remove(path);
    CHECK(report.find("reason=exception stop") != std::string::npos, "elf report wrapper stops on exception when requested");
    CHECK(report.find("steps=") != std::string::npos, "elf stop report still contains run summary");
    CHECK(emu.lastRunSummary().stopReason == "exception stop", "last run summary records exception stop");
}

static void test_emulator_cycle_budget() {
    // ADDIU r1,r0,1 (1 cycle) ; BEQ r0,r0,-1 + NOP (2 cycles per loop step)
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,12); write_u32le(elf,ph+20,12);
    write_u32le(elf,0x80,0x24010001);
    write_u32le(elf,0x84,0x1000FFFF);
    write_u32le(elf,0x88,0x00000000);
    const char* path = "tmp_cycle_budget.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init(), "cycle budget init");
    CHECK(emu.loadElf(path), "cycle budget ELF loads");
    std::remove(path);

    auto s = emu.runEEDiagnostic(1000, 4096, false, 10);
    CHECK(s.stepsExecuted == 6, "cycle budget stops after completing the crossing step");
    CHECK(s.cyclesExecuted == 11, "cycle budget counts branch+delay-slot cycles");
    CHECK(s.stopReason == "cycle budget reached", "cycle budget sets stop reason");
    CHECK(!s.reachedLimit, "cycle budget is not the step limit");
    CHECK(!s.stoppedOnError, "cycle budget stop is not an error");
    CHECK(emu.lastRunSummary().cyclesExecuted == 11, "cycle count stored in last summary");
    CHECK(emu.runSummaryText().find("cycles=11") != std::string::npos, "summary text reports cycles");
    auto cycleTrace = emu.lastTrace(4);
    CHECK(cycleTrace.size() == 2, "cycle stop adds an entry after the initial periodic trace");
    CHECK(std::string(cycleTrace.back().note) == "cycle-stop", "cycle stop trace note recorded");

    // Without a budget the same step count ends at the step limit with identical cycles.
    retrops2::system::Emulator emu2;
    CHECK(emu2.init() && emu2.loadElf("tmp_cycle_budget.elf") == false, "cycle ELF removed after load");
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    retrops2::system::Emulator emu3;
    CHECK(emu3.init() && emu3.loadElf(path), "cycle ELF recreated for step-limit check");
    std::remove(path);
    auto s3 = emu3.runEEDiagnostic(6, 4096);
    CHECK(s3.cyclesExecuted == 11 && s3.reachedLimit, "step limit path still counts cycles");
}

static void test_emulator_trace_controls() {
    // Simple infinite loop: ADDIU r1,r0,1 ; BEQ r0,r0,-1 ; NOP
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,12); write_u32le(elf,ph+20,12);
    write_u32le(elf,0x80,0x24010001);
    write_u32le(elf,0x84,0x1000FFFF);
    write_u32le(elf,0x88,0x00000000);
    const char* path = "tmp_trace_controls.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init(), "trace controls init");
    CHECK(emu.loadElf(path), "trace controls ELF loads");
    std::remove(path);
    emu.clearTrace();
    CHECK(emu.traceEntryCount() == 0 && emu.traceDroppedCount() == 0, "clearTrace resets entries and drop count");

    auto s = emu.runEEDiagnostic(300, 1); // traceEvery=1 -> one entry per step
    CHECK(s.stepsExecuted == 300, "trace run executes full budget");
    CHECK(emu.traceEntryCount() == 256, "trace ring buffer keeps last 256 entries");
    CHECK(emu.traceDroppedCount() == 44, "trace drop count records evicted entries");

    std::string t = emu.traceText(4);
    CHECK(t.find("trace_count=256") != std::string::npos, "traceText reports retained count");
    CHECK(t.find("dropped=44") != std::string::npos, "traceText reports dropped count");
    CHECK(t.find("pc=0x") != std::string::npos, "traceText includes decoded entries");
    CHECK(emu.lastTrace(4).size() == 4, "lastTrace respects maxItems");

    emu.clearTrace();
    CHECK(emu.traceEntryCount() == 0 && emu.traceDroppedCount() == 0, "clearTrace works after long run");
    CHECK(emu.lastTrace(4).empty(), "lastTrace empty after clear");
}

static void test_emulator_diagnostic_elf_sample() {
    // Mirrors scripts/make_diagnostic_elf.py: v0=42 then poll INTC_STAT in a loop.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,24); write_u32le(elf,ph+20,24);
    write_u32le(elf,0x80,0x2402002A); // ADDIU v0,zero,42
    write_u32le(elf,0x84,0x3C011000); // LUI r1,0x1000
    write_u32le(elf,0x88,0x3421F000); // ORI r1,r1,0xF000
    write_u32le(elf,0x8C,0x8C230000); // LW r3,0(r1) (keep v0=42)
    write_u32le(elf,0x90,0x1000FFFE); // BEQ r0,r0,-2 -> 0x8C (LW)
    write_u32le(elf,0x94,0x00000000); // NOP delay slot
    const char* path = "tmp_diag_sample.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init(), "diagnostic sample ELF init");
    std::string report = emu.runElfDiagnosticAndReport(path, 200, 8, 4096);
    std::remove(path);
    CHECK(report.find("steps=200") != std::string::npos, "diagnostic sample report has run summary");
    CHECK(report.find("pc=0x") != std::string::npos, "diagnostic sample report has CPU state");
    CHECK(report.find("INTC_STAT") != std::string::npos, "diagnostic sample report names polled MMIO");
    CHECK(emu.eeReg(2) == 42u, "diagnostic sample sets v0=42");
    CHECK(emu.status().state != retrops2::system::EmulatorState::Error, "diagnostic sample stays out of Error");
}

static void test_emulator_boot_diagnostic_report() {
    // ELF that reads INTC_STAT (MMIO) in a loop to generate mmio log entries.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,20); write_u32le(elf,ph+20,20);
    write_u32le(elf,0x80,0x3C011000); // LUI r1,0x1000
    write_u32le(elf,0x84,0x3421F000); // ORI r1,r1,0xF000 (INTC_STAT)
    write_u32le(elf,0x88,0x8C220000); // LW r2,0(r1)
    write_u32le(elf,0x8C,0x1000FFFD); // BEQ r0,r0,-3 (loop back to 0x88)
    write_u32le(elf,0x90,0x00000000); // NOP
    const char* path = "tmp_boot_diag.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init(), "emulator init for boot diagnostic report");
    CHECK(emu.loadElf(path), "emulator loads boot diagnostic ELF");
    std::remove(path);
    emu.setMmioLogging(true);
    (void)emu.runEEDiagnostic(200, 64);
    std::string report = emu.bootDiagnosticReport(8);
    CHECK(report.find("steps=") != std::string::npos, "boot diagnostic report contains run summary");
    CHECK(report.find("pc=0x") != std::string::npos, "boot diagnostic report contains cpu state");
    CHECK(report.find("mmio_count=") != std::string::npos, "boot diagnostic report contains mmio count");
    CHECK(report.find("mmio_top:") != std::string::npos, "boot diagnostic report contains mmio_top");
    CHECK(report.find("INTC_STAT") != std::string::npos, "boot diagnostic report names INTC_STAT");

    // Convenience wrapper should run + return report in one call.
    retrops2::system::Emulator emu2;
    CHECK(emu2.init() && emu2.loadElf(path) == false, "boot diagnostic wrapper missing ELF fails cleanly");
    {
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size());
    }
    retrops2::system::Emulator emu3;
    CHECK(emu3.init() && emu3.loadElf(path), "emulator loads ELF for diagnostic wrapper");
    std::remove(path);
    std::string report2 = emu3.runBiosDiagnosticAndReport(120, 8, 64);
    CHECK(report2.find("steps=") != std::string::npos, "wrapper report contains run summary");
    CHECK(report2.find("pc=0x") != std::string::npos, "wrapper report contains cpu state");
    CHECK(report2.find("mmio_top:") != std::string::npos, "wrapper report contains mmio top");
}


static void test_emulator_trace_events_filter_and_mmio_names() {
    // Trace events filter: plain "run" entries are hidden, notable events remain.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,12); write_u32le(elf,ph+20,12);
    write_u32le(elf,0x80,0x1000FFFF); // BEQ r0,r0,-1
    write_u32le(elf,0x84,0x00000000); // NOP
    const char* path = "tmp_trace_events.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "trace events filter init/load");
    std::remove(path);
    emu.clearTrace();
    emu.runEEDiagnostic(10, 1); // plain run entries
    emu.setBreakpoint(emu.eePc());
    emu.runEEDiagnostic(1, 1); // breakpoint event
    std::string all = emu.traceText(32, false);
    std::string events = emu.traceText(32, true);
    CHECK(all.find("OK run") != std::string::npos, "traceText includes run entries by default");
    CHECK(events.find("filter=events") != std::string::npos, "traceText events filter marks header");
    CHECK(events.find("breakpoint") != std::string::npos, "traceText events filter keeps breakpoint event");
    CHECK(events.find("OK run") == std::string::npos, "traceText events filter hides plain run entries");

    // MMIO name coverage for newly named registers.
    retrops2::system::Emulator emu2;
    CHECK(emu2.init(), "mmio name coverage init");
    emu2.setMmioLogging(true);
    emu2.clearMmioLog();
    std::vector<uint8_t> elf2(0x140, 0);
    elf2[0]=0x7F; elf2[1]='E'; elf2[2]='L'; elf2[3]='F';
    elf2[4]=1; elf2[5]=1; elf2[6]=1;
    write_u16le(elf2,16,2); write_u16le(elf2,18,8); write_u32le(elf2,20,1);
    write_u32le(elf2,24,0x00100000); write_u32le(elf2,28,0x34);
    write_u16le(elf2,40,52); write_u16le(elf2,42,32); write_u16le(elf2,44,1);
    size_t ph2=0x34;
    write_u32le(elf2,ph2+0,1); write_u32le(elf2,ph2+4,0x80); write_u32le(elf2,ph2+8,0x00100000);
    write_u32le(elf2,ph2+12,0x00100000); write_u32le(elf2,ph2+16,40); write_u32le(elf2,ph2+20,40);
    auto put32=[&](size_t o,uint32_t v){ write_u32le(elf2,o,v); };
    put32(0x80, 0x3C011200); // LUI r1,0x1200
    put32(0x84, 0x34211030); // ORI r1,0x1030 -> GS_SIGLBLID
    put32(0x88, 0x8C220000); // LW r2,0(r1)
    put32(0x8C, 0x3C031000); // LUI r3,0x1000
    put32(0x90, 0x3463F430); // ORI r3,0xF430 -> MCH_RICM
    put32(0x94, 0x8C640000); // LW r4,0(r3)
    put32(0x98, 0x3C051000); // LUI r5,0x1000
    put32(0x9C, 0x34A52000); // ORI r5,0x2000 -> IPU_CMD
    put32(0xA0, 0x8CA60000); // LW r6,0(r5)
    put32(0xA4, 0x00000000); // NOP
    const char* path2 = "tmp_mmio_names.elf";
    { std::ofstream f(path2, std::ios::binary); f.write(reinterpret_cast<const char*>(elf2.data()), (std::streamsize)elf2.size()); }
    CHECK(emu2.loadElf(path2), "mmio name coverage ELF loads");
    std::remove(path2);
    emu2.runEEDiagnostic(10, 1);
    std::string log = emu2.mmioLogText(32);
    CHECK(log.find("GS_SIGLBLID") != std::string::npos, "mmio log names GS_SIGLBLID");
    CHECK(log.find("MCH_RICM") != std::string::npos, "mmio log names MCH_RICM");
    CHECK(log.find("IPU_CMD") != std::string::npos, "mmio log names IPU_CMD");
}

static void test_emulator_trace_export_controls() {
    // Loop ELF produces plain run entries; a breakpoint produces a notable event.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,12); write_u32le(elf,ph+20,12);
    write_u32le(elf,0x80,0x1000FFFF); // BEQ r0,r0,-1
    write_u32le(elf,0x84,0x00000000); // NOP
    const char* path = "tmp_trace_export.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "trace export init/load");
    std::remove(path);
    emu.clearTrace();
    emu.setTraceMax(64);
    emu.runEEDiagnostic(200, 1); // 200 entries -> 64 retained, 136 dropped
    std::string all = emu.traceExportText();
    CHECK(all.find("trace_export count=64 shown=64 dropped=136 capacity=64 filter=all") != std::string::npos,
        "trace export header reports full retained count and capacity");
    const size_t pcLines = std::count(all.begin(), all.end(), '\n');
    CHECK(pcLines == 65, "trace export includes every retained entry");
    CHECK(all.find("OK run") != std::string::npos, "trace export includes run entries by default");

    std::string tail = emu.traceExportText(10);
    CHECK(tail.find("count=64 shown=10") != std::string::npos, "trace export respects optional maxItems");
    CHECK(std::count(tail.begin(), tail.end(), '\n') == 11, "trace export emits requested entry count");

    emu.setBreakpoint(emu.eePc());
    emu.runEEDiagnostic(1, 1); // adds a breakpoint event
    std::string events = emu.traceExportText(0, true);
    CHECK(events.find("filter=events") != std::string::npos, "trace event export marks header filter");
    CHECK(events.find("breakpoint") != std::string::npos, "trace event export keeps breakpoint event");
    CHECK(events.find("OK run") == std::string::npos, "trace event export hides plain run entries");

    emu.clearTrace();
    std::string empty = emu.traceExportText();
    CHECK(empty.find("trace_export count=0 shown=0 dropped=0") != std::string::npos, "trace export after clear reports zero");
    CHECK(empty.find("(no matching trace entries)") != std::string::npos, "trace export after clear has empty marker");
}

static void test_emulator_trace_capacity_and_intc_raise() {
    retrops2::system::Emulator emu;
    CHECK(emu.init(), "trace capacity/init ok");
    emu.clearTrace();
    emu.setTraceMax(16);
    CHECK(emu.traceMax() == 16, "setTraceMax clamps to minimum 16");
    emu.setTraceMax(100000);
    CHECK(emu.traceMax() == 65536, "setTraceMax clamps to maximum 65536");

    // Infinite loop ELF with traceEvery=1 fills the trace quickly.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,12); write_u32le(elf,ph+20,12);
    write_u32le(elf,0x80,0x1000FFFF); // BEQ r0,r0,-1
    const char* path = "tmp_trace_cap.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }
    CHECK(emu.loadElf(path), "trace capacity ELF loads");
    std::remove(path);

    emu.setTraceMax(32);
    emu.runEEDiagnostic(80, 1);
    CHECK(emu.traceEntryCount() == 32, "trace capacity trims to configured max");
    CHECK(emu.traceDroppedCount() == 48, "trace drop counter accounts for trimmed entries");
    emu.setTraceMax(64);
    CHECK(emu.traceEntryCount() == 32 && emu.traceDroppedCount() == 48, "increasing trace limit keeps existing entries");

    emu.intcSetMask(1u << 9);
    emu.intcRaise(9);
    CHECK(emu.intcStatus() == (1u << 9) && emu.intcPending() == (1u << 9), "intcRaise sets status and pending");
    std::string st = emu.intcStatusText();
    CHECK(st.find("intc_pending=0x0200") != std::string::npos, "intcStatusText reports pending mask");
    emu.intcAcknowledge(9);
    CHECK(emu.intcStatus() == 0 && emu.intcPending() == 0, "intcAcknowledge clears status");
}

static void test_emulator_vblank_diagnostic_events() {
    // Loop ELF: BEQ r0,r0,-1 ; NOP (2 EE cycles per step).
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,12); write_u32le(elf,ph+20,12);
    write_u32le(elf,0x80,0x1000FFFF); // BEQ r0,r0,-1
    write_u32le(elf,0x84,0x00000000); // NOP
    const char* path = "tmp_vblank_diag.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "VBlank diagnostic ELF loads");
    CHECK(!emu.vBlankEnabled(), "emulator VBlank source disabled by default");
    emu.setVBlankFrameCycles(1024);
    emu.setVBlankEndDelayCycles(256);
    emu.intcSetMask((1u << 2) | (1u << 3));
    CHECK(emu.vBlankFrameCycles() == 1024 && emu.vBlankEndDelayCycles() == 256, "emulator VBlank settings applied");
    emu.setVBlankEnabled(true);

    // 128 steps * 2 cycles = 256 cycles -> VBlankEnd only.
    emu.runEEDiagnostic(128, 1024);
    CHECK(emu.intcPending() == (1u << 3) && emu.vBlankFrameCount() == 0, "VBlankEnd raised before first frame boundary");
    // Another 384 steps -> 1024 cycles -> VBlankStart.
    emu.runEEDiagnostic(384, 1024);
    CHECK((emu.intcPending() & (1u << 2)) != 0 && emu.vBlankFrameCount() == 1, "VBlankStart raised at frame boundary");
    emu.runEEDiagnostic(512, 1024);
    CHECK(emu.vBlankFrameCount() == 2, "second frame boundary increments VBlank frame count");

    // stepEE also drives the VBlank clock (512 steps * 2 cycles = one full frame).
    CHECK(emu.stepEE(512) == 512, "stepEE runs with VBlank enabled");
    CHECK(emu.vBlankFrameCount() == 3 && (emu.intcPending() & (1u << 2)) != 0, "stepEE advances VBlank past third frame");

    std::string st = emu.vBlankStatusText();
    CHECK(st.find("vblank enabled=1 frame_cycles=1024 end_delay=256 frames=3") != std::string::npos,
        "vBlankStatusText reports VBlank clock state");
    CHECK(st.find("intc_status=") != std::string::npos, "vBlankStatusText includes INTC status");

    emu.setVBlankEnabled(false);
    emu.runEEDiagnostic(1024, 1024);
    CHECK(emu.vBlankFrameCount() == 3, "disabled VBlank source does not raise further frames");

    // Reload preserves configuration but resets runtime counters.
    emu.setVBlankEnabled(true);
    CHECK(emu.loadElf(path), "VBlank diagnostic ELF reloads");
    CHECK(emu.vBlankEnabled() && emu.vBlankFrameCount() == 0, "loadElf keeps VBlank settings and resets frame count");
    std::remove(path);
}

static void test_emulator_vblank_ee_interrupt_delivery() {
    // ELF: Status = IE + IM3 + IM4 (0x1801), then loop forever: BEQ r0,r0,-1 ; NOP.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,16); write_u32le(elf,ph+20,16);
    write_u32le(elf,0x80,0x24011801); // ADDIU r1,r0,0x1801 (IE=1, IM3=1, IM4=1)
    write_u32le(elf,0x84,0x40816000); // MTC0 r1, Status
    write_u32le(elf,0x88,0x1000FFFF); // BEQ r0,r0,-1
    write_u32le(elf,0x8C,0x00000000); // NOP
    const char* path = "tmp_vblank_irq.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "VBlank IRQ ELF loads");
    emu.setVBlankFrameCycles(1024);
    emu.setVBlankEndDelayCycles(256);
    emu.intcSetMask((1u << 2) | (1u << 3));
    emu.setVBlankEnabled(true);
    CHECK(emu.eeInterruptPendingMask() == 0, "no EE interrupt pending before VBlank events");

    // 128 steps = 254 cycles (2 setup instructions + 126 loop steps): no event yet.
    auto s1 = emu.runEEDiagnostic(128, 1024, true);
    CHECK(s1.stepsExecuted == 128 && s1.exceptions == 0, "no interrupt before VBlankEnd delay");
    // Step 129 reaches 256 cycles -> VBlankEnd; step 130 delivers EE interrupt via IP4.
    auto s2 = emu.runEEDiagnostic(2, 1024, true);
    CHECK(s2.stepsExecuted == 2 && s2.exceptions == 1 && s2.stopReason == "exception stop",
        "VBlankEnd delivers one EE interrupt with stop-on-exception");
    CHECK(emu.vBlankFrameCount() == 0 && (emu.intcPending() & (1u << 3)) != 0,
        "VBlankEnd line remains pending until acknowledged");
    CHECK(emu.eeInterruptPendingMask() == 0x10, "VBlankEnd maps to EE Cause.IP4");
    CHECK(emu.eePc() == 0x80000180u && emu.eeCop0(14) == 0x00100008u,
        "VBlank interrupt vectors to 0x80000180 with EPC at loop branch");
    CHECK(((emu.eeCop0(13) >> 8) & 0xFFu) == 0x10 && ((emu.eeCop0(13) >> 2) & 0x1Fu) == 0,
        "Cause.IP4 recorded with interrupt ExcCode 0");
    std::string st = emu.schedulerStatusText();
    CHECK(st.find("ee_ip=0x10") != std::string::npos, "schedulerStatusText reports EE pending IP mask");
    CHECK(st.find("vblank enabled=1") != std::string::npos && st.find("intc_status=") != std::string::npos,
        "schedulerStatusText includes VBlank and INTC state");

    // Reload and unmask only VBlankStart to verify IP3 delivery without VBlankEnd.
    emu.intcAcknowledge(3);
    CHECK(emu.eeInterruptPendingMask() == 0, "acknowledging VBlankEnd clears EE pending IP4");
    CHECK(emu.loadElf(path), "VBlank IRQ ELF reloads for VBlankStart phase");
    emu.intcSetMask(1u << 2);
    CHECK(emu.vBlankEnabled() && emu.vBlankFrameCount() == 0, "VBlank settings survive reload");
    auto s3 = emu.runEEDiagnostic(514, 1024, true);
    CHECK(s3.stepsExecuted == 514 && s3.exceptions == 1 && s3.stopReason == "exception stop",
        "VBlankStart delivers one EE interrupt at frame boundary");
    CHECK(emu.vBlankFrameCount() == 1 && emu.eeInterruptPendingMask() == 0x08,
        "VBlankStart maps to EE Cause.IP3");
    CHECK(((emu.eeCop0(13) >> 8) & 0xFFu) == 0x08 && emu.eePc() == 0x80000180u,
        "Cause.IP3 recorded at interrupt vector");
    std::remove(path);
}

static void test_emulator_mmio_timer_ee_interrupt_delivery() {
    // ELF configures T0 and INTC_MASK through MMIO (SW), enables Status.IE + IM0
    // via MTC0, then loops forever: BEQ r0,r0,-1 ; NOP.
    // T0: COMPARE=8, MODE=CUE(0x80)|CMPE(0x100)|CLKS=1/16 (0x04) => 0x184.
    // INTC_MASK: bit 9 (Timer0) = 0x200.
    std::vector<uint8_t> elf(0x100, 0);
    elf[0]=0x7F; elf[1]='E'; elf[2]='L'; elf[3]='F';
    elf[4]=1; elf[5]=1; elf[6]=1;
    write_u16le(elf,16,2); write_u16le(elf,18,8); write_u32le(elf,20,1);
    write_u32le(elf,24,0x00100000); write_u32le(elf,28,0x34);
    write_u16le(elf,40,52); write_u16le(elf,42,32); write_u16le(elf,44,1);
    size_t ph=0x34;
    write_u32le(elf,ph+0,1); write_u32le(elf,ph+4,0x80); write_u32le(elf,ph+8,0x00100000);
    write_u32le(elf,ph+12,0x00100000); write_u32le(elf,ph+16,52); write_u32le(elf,ph+20,52);
    write_u32le(elf,0x80,0x3C011000); // LUI r1,0x1000   -> 0x10000000 (T0 base)
    write_u32le(elf,0x84,0x24020008); // ADDIU r2,r0,8
    write_u32le(elf,0x88,0xAC220020); // SW r2,0x20(r1)  -> T0_COMPARE = 8
    write_u32le(elf,0x8C,0x3C031000); // LUI r3,0x1000
    write_u32le(elf,0x90,0x3463F010); // ORI r3,r3,0xF010 -> 0x1000F010 (INTC_MASK)
    write_u32le(elf,0x94,0x24020200); // ADDIU r2,r0,0x200 (INTC line 9)
    write_u32le(elf,0x98,0xAC620000); // SW r2,0(r3)     -> INTC_MASK = 0x200
    write_u32le(elf,0x9C,0x24020101); // ADDIU r2,r0,0x0101 (IE=1, IM0=1 in simplified Status[15:8])
    write_u32le(elf,0xA0,0x40826000); // MTC0 r2, Status
    write_u32le(elf,0xA4,0x24020184); // ADDIU r2,r0,0x184 (CLKS=1/16, CUE, CMPE)
    write_u32le(elf,0xA8,0xAC220010); // SW r2,0x10(r1)  -> T0_MODE = 0x184
    write_u32le(elf,0xAC,0x1000FFFF); // BEQ r0,r0,-1
    write_u32le(elf,0xB0,0x00000000); // NOP
    const char* path = "tmp_timer_irq.elf";
    { std::ofstream f(path, std::ios::binary); f.write(reinterpret_cast<const char*>(elf.data()), (std::streamsize)elf.size()); }

    retrops2::system::Emulator emu;
    CHECK(emu.init() && emu.loadElf(path), "MMIO timer IRQ ELF loads");
    CHECK(emu.intcStatus() == 0 && emu.intcMask() == 0 && emu.eeTimerMode(0) == 0,
        "INTC and T0 start clear");
    auto s = emu.runEEDiagnostic(120, 4096, true);
    std::remove(path);

    CHECK(emu.intcMask() == 0x0200, "ELF MMIO SW sets INTC_MASK for Timer0");
    CHECK(emu.eeTimerMode(0) == 0x0184, "ELF MMIO SW sets T0 MODE (CLKS=1/16, CUE, CMPE)");
    CHECK(s.exceptions == 1 && s.stopReason == "exception stop",
        "MMIO-configured T0 compare raises one EE interrupt");
    CHECK(emu.intcPending() == 0x0200 && emu.eeInterruptPendingMask() == 0x01,
        "Timer0 INTC line maps to EE Cause.IP0");
    CHECK(emu.eePc() == 0x80000180u && emu.eeCop0(14) == 0x0010002Cu,
        "timer interrupt vectors to 0x80000180 with EPC at loop branch");
    CHECK(((emu.eeCop0(13) >> 8) & 0xFFu) == 0x01 && ((emu.eeCop0(13) >> 2) & 0x1Fu) == 0,
        "Cause.IP0 recorded with interrupt ExcCode 0");
    std::string ts = emu.eeTimerStatusText();
    CHECK(ts.find("t0 count=") != std::string::npos && ts.find("compare=0x00000008") != std::string::npos
        && ts.find("mode=0x0184") != std::string::npos && ts.find("target=1") != std::string::npos
        && ts.find("intc_line=9") != std::string::npos,
        "eeTimerStatusText reports T0 state and INTC line");
    CHECK(emu.schedulerStatusText().find("ee_ip=0x01") != std::string::npos,
        "schedulerStatusText reports Timer0 EE pending IP0");

    emu.intcAcknowledge(9);
    CHECK(emu.eeInterruptPendingMask() == 0, "acknowledging Timer0 INTC line clears EE IP0");
}

int main() {
    std::cout << "RetroPS2 basic tests\n";
    test_bios_validator_rejects_bad_size();
    test_bios_validator_accepts_4mb_nonzero();
    test_bios_validator_rejects_zeroed();
    test_iso_region_from_serial();
    test_iso_inspect_missing_file();
    test_iso_inspect_small_file();
    test_iso_inspect_finds_serial();
    test_memory_ram_read_write();
    test_memory_bios_load_and_read();
    test_emulator_bios_boot_diagnostics_synthetic();
    test_ee_interpreter_basic_ops();
    test_ee_interpreter_more_ops();
    test_ee_interpreter_jal_and_bytes();
    test_ee_delay_slot_basic();
    test_ee_delay_slot_not_taken();
    test_ee_exception_syscall_bev_vector();
    test_ee_exception_ram_vector_without_bev();
    test_ee_exception_in_delay_slot_sets_bd();
    test_ee_eret_restores_status();
    test_ee_unimplemented_raises_ri();
    test_ee_sync_cache_pref_noop();
    test_intc_raise_mask_ack();
    test_intc_line_names_and_status_text();
    test_timers_raise_intc_line();
    test_ee_takes_interrupt();
    test_ee_ignores_masked_interrupt();
    test_emulator_timer_interrupt_flow();
    test_elf_loader_loads_pt_load();
    test_ee_runs_elf_entry_instructions();
    test_mmio_logging_records_unmapped_access();
    test_memory_intc_mmio_handler();
    test_timer_prescaler_and_status_flags();
    test_timer_mmio_regs();
    test_emulator_mmio_log_names();
    test_emulator_known_mmio_filter();
    test_emulator_mmio_top_summary();
    test_emulator_sif_dmac_mmio_stub();
    test_emulator_intc_mmio_wired();
    test_emulator_exception_does_not_poison_status();
    test_emulator_stop_on_exception();
    test_emulator_run_diagnostic_summary();
    test_emulator_breakpoint_stops_run();
    test_emulator_multiple_breakpoints();
    test_emulator_elf_diagnostic_report_wrapper();
    test_emulator_diagnostic_elf_sample();
    test_emulator_elf_report_stop_on_exception();
    test_emulator_cycle_budget();
    test_emulator_trace_controls();
    test_emulator_trace_events_filter_and_mmio_names();
    test_emulator_trace_export_controls();
    test_emulator_trace_capacity_and_intc_raise();
    test_vblank_source_frame_events();
    test_emulator_vblank_diagnostic_events();
    test_emulator_vblank_ee_interrupt_delivery();
    test_emulator_mmio_timer_ee_interrupt_delivery();
    test_emulator_boot_diagnostic_report();
    std::cout << "Failures: " << g_fail << "\n";
    return g_fail == 0 ? 0 : 1;
}
