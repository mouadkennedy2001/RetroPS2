#include "core/system/emulator.h"
#include "bios/bios_validator.h"
#include "loader/iso_loader.h"
#include "loader/elf_loader.h"
#include <fstream>
#include <vector>
#include <cstring>
#include <cstdio>
#include <algorithm>

namespace retrops2::system {

Emulator::Emulator() : ee_(memory_) {}
Emulator::~Emulator() { shutdown(); }

// Simplified wiring: INTC timer lines 9..11 appear on EE Cause.IP bits 0..2.
// Other INTC lines are recorded in status/mask but not wired to the EE yet.
static uint8_t eeIpFromIntc(uint16_t pending) {
    uint8_t ip = 0;
    if (pending & (1u << static_cast<uint32_t>(retrops2::sched::IntcLine::Timer0))) ip |= 1u << 0;
    if (pending & (1u << static_cast<uint32_t>(retrops2::sched::IntcLine::Timer1))) ip |= 1u << 1;
    if (pending & (1u << static_cast<uint32_t>(retrops2::sched::IntcLine::Timer2))) ip |= 1u << 2;
    return ip;
}

bool Emulator::init() {
    status_ = EmulatorStatus{};
    memory_.reset();
    intc_.reset();
    timers_.reset();
    status_.state = EmulatorState::Ready;
    return true;
}

bool Emulator::configureEeTimer(uint32_t idx, uint32_t compare, uint32_t mode) {
    return timers_.configure(idx, compare, mode);
}

uint32_t Emulator::eeTimerCount(uint32_t idx) const {
    return timers_.count(idx);
}

void Emulator::shutdown() {
    status_.state = EmulatorState::Uninitialized;
    status_.biosPath.clear();
    status_.gamePath.clear();
    status_.fps = 0.0f;
    status_.speedPercent = 0.0f;
}

bool Emulator::loadBios(const std::string& path) {
    auto r = retrops2::bios::validateBiosFile(path);
    if (!r.valid) {
        status_.state = EmulatorState::Error;
        status_.lastError = "BIOS invalid: " + r.error;
        return false;
    }
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) { status_.state = EmulatorState::Error; status_.lastError = "Cannot open BIOS file."; return false; }
    std::streamsize sz = f.tellg();
    f.seekg(0, std::ios::beg);
    std::vector<uint8_t> buf((size_t)sz);
    if (!f.read(reinterpret_cast<char*>(buf.data()), sz)) { status_.state = EmulatorState::Error; status_.lastError = "Cannot read BIOS file."; return false; }
    std::string memErr;
    if (!memory_.loadBios(buf.data(), buf.size(), memErr)) {
        status_.state = EmulatorState::Error;
        status_.lastError = "BIOS memory load failed: " + memErr;
        return false;
    }
    status_.biosPath = path;
    // PS2 reset vector (EE) is at 0xBFC00000 (KSEG1 BIOS). This is a diagnostic starting point only.
    trace_.clear();
    intc_.reset();
    timers_.reset();
    ee_.reset(0xBFC00000);
    status_.state = EmulatorState::BiosLoaded;
    status_.lastError.clear();
    return true;
}

bool Emulator::loadBiosFromFile(const std::string& path) { return loadBios(path); }

bool Emulator::loadGame(const std::string& isoPath) {
    if (status_.biosPath.empty()) {
        status_.state = EmulatorState::Error;
        status_.lastError = "No BIOS configured.";
        return false;
    }
    auto iso = retrops2::loader::inspectIso(isoPath);
    if (!iso.valid) {
        status_.state = EmulatorState::Error;
        status_.lastError = "ISO invalid: " + iso.error;
        return false;
    }
    status_.gamePath = isoPath;
    status_.state = EmulatorState::GameLoaded;
    // Honest: parsing succeeds, but emulation core cannot boot yet.
    status_.lastError = "ISO parsed (serial=" + iso.serial + "). Emulation core not implemented yet; boot unavailable.";
    return false;
}

bool Emulator::start() {
    status_.lastError = "Cannot start: EE/IOP/GS/SPU2 execution core not implemented.";
    status_.state = (status_.gamePath.empty() ? EmulatorState::Ready : EmulatorState::GameLoaded);
    return false;
}

void Emulator::pause() { if (status_.state == EmulatorState::Running) status_.state = EmulatorState::Paused; }
void Emulator::resume() { /* no-op until running is possible */ }
void Emulator::reset() { status_.state = status_.biosPath.empty() ? EmulatorState::Ready : EmulatorState::BiosLoaded; status_.gamePath.clear(); }
void Emulator::stop() { status_.state = status_.biosPath.empty() ? EmulatorState::Ready : EmulatorState::BiosLoaded; status_.gamePath.clear(); status_.fps = 0; status_.speedPercent = 0; }

void Emulator::pushTrace(uint32_t pc, uint32_t instr, bool ok, const std::string& note) {
    TraceEntry e{};
    e.pc = pc;
    e.instr = instr;
    e.ok = ok;
    std::memset(e.note, 0, sizeof(e.note));
    std::strncpy(e.note, note.c_str(), sizeof(e.note) - 1);
    trace_.push_back(e);
    if (trace_.size() > traceMax_) {
        trace_.erase(trace_.begin(), trace_.begin() + (trace_.size() - traceMax_));
    }
}

std::vector<Emulator::TraceEntry> Emulator::lastTrace(size_t maxItems) const {
    if (maxItems >= trace_.size()) return trace_;
    const size_t start = trace_.size() - maxItems;
    return std::vector<TraceEntry>(trace_.begin() + static_cast<std::vector<TraceEntry>::difference_type>(start), trace_.end());
}

int Emulator::stepEE(int steps) {
    if (steps <= 0) return 0;
    int done = 0;
    for (int i = 0; i < steps; ++i) {
        uint32_t pc = ee_.regs().pc;
        uint32_t instr = memory_.read32(pc);
        const uint64_t cyclesBefore = ee_.regs().cycles;
        ee_.setInterruptPending(eeIpFromIntc(intc_.pending()));
        auto r = ee_.step();
        timers_.tick(ee_.regs().cycles - cyclesBefore, intc_);
        if (!r.ok) {
            status_.state = EmulatorState::Error;
            status_.lastError = r.error;
            pushTrace(pc, instr, false, r.error);
            break;
        }
        if (r.exceptionTaken) {
            char note[48];
            std::snprintf(note, sizeof(note), "EXC %u -> 0x%08X", (unsigned)r.exceptionCode, (unsigned)ee_.regs().pc);
            pushTrace(pc, instr, true, note);
            if (status_.lastError.empty()) {
                status_.lastError = "Exception raised (code=" + std::to_string(r.exceptionCode) + ") at pc=0x" ;
                char hex[16];
                std::snprintf(hex, sizeof(hex), "%08X", (unsigned)pc);
                status_.lastError += hex;
            }
        } else {
            pushTrace(pc, instr, true, "");
        }
        done++;
    }
    return done;
}

int Emulator::runEEUntilError(int maxSteps) {
    if (maxSteps <= 0) return 0;
    int done = 0;
    for (int i = 0; i < maxSteps; ++i) {
        uint32_t pc = ee_.regs().pc;
        uint32_t instr = memory_.read32(pc);
        const uint64_t cyclesBefore = ee_.regs().cycles;
        ee_.setInterruptPending(eeIpFromIntc(intc_.pending()));
        auto r = ee_.step();
        timers_.tick(ee_.regs().cycles - cyclesBefore, intc_);
        if (!r.ok) {
            status_.state = EmulatorState::Error;
            status_.lastError = r.error;
            pushTrace(pc, instr, false, r.error);
            break;
        }
        // keep trace lighter for bulk runs: record only every 1024th + errors (errors handled above)
        if ((done % 1024) == 0) pushTrace(pc, instr, true, "run");
        done++;
    }
    return done;
}

bool Emulator::loadElf(const std::string& path) {
    auto r = retrops2::loader::loadElf32IntoMemory(path, memory_);
    if (!r.success) {
        status_.state = EmulatorState::Error;
        status_.lastError = "ELF load failed: " + r.error;
        return false;
    }
    trace_.clear();
    intc_.reset();
    timers_.reset();
    ee_.reset(r.entryPoint);
    status_.gamePath = path;
    status_.state = EmulatorState::GameLoaded;
    status_.lastError.clear();
    return true;
}

EmulatorStatus Emulator::status() const { return status_; }

} // namespace retrops2::system
