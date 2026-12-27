#include "core/system/emulator.h"
#include "bios/bios_validator.h"
#include "loader/iso_loader.h"
#include "loader/elf_loader.h"
#include <fstream>
#include <vector>
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <unordered_map>
#include <utility>
#include <string>

namespace retrops2::system {

namespace {
struct CoreMmioHandler final : retrops2::memory::IMmioHandler {
    retrops2::sched::InterruptController& intc;
    retrops2::sched::Timers& timers;
    std::unordered_map<uint32_t, uint32_t> regs;
    CoreMmioHandler(retrops2::sched::InterruptController& i, retrops2::sched::Timers& t) : intc(i), timers(t) {
        // Conservative defaults for BIOS polling (stubs, not full device models).
        regs[0x1000F520u] = 0x1201u; // DMAC_ENABLER (common reset value observed on PS2)
        regs[0x1000F590u] = 0x0000u; // DMAC_ENABLEW
    }
    bool mmioRead(uint32_t phys, uint32_t& value) override {
        if (phys == 0x1000F000u) { value = intc.status(); return true; } // INTC_STAT
        if (phys == 0x1000F010u) { value = intc.mask(); return true; }   // INTC_MASK
        if (timers.mmioRead(phys, value)) return true;
        // SIF + DMAC + GIF/VIF/GS/IPU/MCH basic stored registers (stub).
        switch (phys) {
            case 0x1000F130u: case 0x1000F180u:
            case 0x1000F200u: case 0x1000F210u: case 0x1000F220u: case 0x1000F230u:
            case 0x1000F240u: case 0x1000F260u:
            case 0x1000F430u: case 0x1000F440u:
            case 0x1000E000u: case 0x1000E010u: case 0x1000E020u: case 0x1000E030u:
            case 0x1000E040u: case 0x1000E050u: case 0x1000F520u: case 0x1000F590u:
            case 0x10002000u: case 0x10002010u: case 0x10002020u: case 0x10002030u:
            case 0x10003000u: case 0x10003010u: case 0x10003020u:
            case 0x10003040u: case 0x10003050u: case 0x10003060u: case 0x10003070u:
            case 0x10003080u: case 0x10003090u: case 0x100030A0u:
            case 0x10003C00u: case 0x10003C10u: case 0x10003C20u: case 0x10003C30u:
            case 0x10003C40u: case 0x10003C50u:
            case 0x10003C80u: case 0x10003C90u: case 0x10003CA0u: case 0x10003CB0u:
            case 0x10003CC0u: case 0x10003CD0u:
            case 0x12000000u: case 0x12000020u: case 0x12000030u: case 0x12000040u:
            case 0x12000050u: case 0x12000060u: case 0x12000070u:
            case 0x12001000u: case 0x12001010u: case 0x12001020u: case 0x12001030u:
                value = regs.count(phys) ? regs[phys] : 0u;
                return true;
            default:
                break;
        }
        return false;
    }
    bool mmioWrite(uint32_t phys, uint32_t value) override {
        if (phys == 0x1000F000u) { intc.acknowledgeMask(static_cast<uint16_t>(value & 0xFFFFu)); return true; } // write-1-to-clear
        if (phys == 0x1000F010u) { intc.toggleMask(static_cast<uint16_t>(value & 0xFFFFu)); return true; }      // write-1-to-toggle
        if (timers.mmioWrite(phys, value)) return true;
        switch (phys) {
            case 0x1000F130u: case 0x1000F180u:
            case 0x1000F200u: case 0x1000F210u: case 0x1000F220u: case 0x1000F230u:
            case 0x1000F240u: case 0x1000F260u:
            case 0x1000F430u: case 0x1000F440u:
            case 0x1000E000u: case 0x1000E010u: case 0x1000E020u: case 0x1000E030u:
            case 0x1000E040u: case 0x1000E050u: case 0x1000F520u: case 0x1000F590u:
            case 0x10002000u: case 0x10002010u: case 0x10002020u: case 0x10002030u:
            case 0x10003000u: case 0x10003010u: case 0x10003020u:
            case 0x10003040u: case 0x10003050u: case 0x10003060u: case 0x10003070u:
            case 0x10003080u: case 0x10003090u: case 0x100030A0u:
            case 0x10003C00u: case 0x10003C10u: case 0x10003C20u: case 0x10003C30u:
            case 0x10003C40u: case 0x10003C50u:
            case 0x10003C80u: case 0x10003C90u: case 0x10003CA0u: case 0x10003CB0u:
            case 0x10003CC0u: case 0x10003CD0u:
            case 0x12000000u: case 0x12000020u: case 0x12000030u: case 0x12000040u:
            case 0x12000050u: case 0x12000060u: case 0x12000070u:
            case 0x12001000u: case 0x12001010u: case 0x12001020u: case 0x12001030u:
                regs[phys] = value;
                return true;
            default:
                break;
        }
        return false;
    }
};

inline bool isTraceEvent(const Emulator::TraceEntry& e) {
    return !e.ok || (e.note[0] != '\0' && std::strcmp(e.note, "run") != 0);
}

std::string traceEntriesText(const std::vector<Emulator::TraceEntry>& entries, size_t start, size_t end) {
    char line[176];
    std::string out;
    for (size_t i = start; i < end; ++i) {
        const auto& e = entries[i];
        std::snprintf(line, sizeof(line), "pc=0x%08X instr=0x%08X %s %s\n",
            (unsigned)e.pc, (unsigned)e.instr, e.ok ? "OK" : "ERR", e.note);
        out += line;
    }
    return out;
}
} // namespace

Emulator::Emulator() : ee_(memory_) {
    intcMmio_ = std::make_unique<CoreMmioHandler>(intc_, timers_);
    memory_.setMmioHandler(intcMmio_.get());
}
Emulator::~Emulator() { shutdown(); }

// Simplified diagnostic wiring (NOT real PS2 INTC -> EE IRQ routing):
//   INTC timer lines 9..11 -> EE Cause.IP bits 0..2
//   INTC VBlankStart (2)    -> EE Cause.IP bit 3
//   INTC VBlankEnd (3)      -> EE Cause.IP bit 4
// All other INTC lines are recorded in status/mask but not wired to the EE yet.
static uint8_t eeIpFromIntc(uint16_t pending) {
    uint8_t ip = 0;
    if (pending & (1u << static_cast<uint32_t>(retrops2::sched::IntcLine::Timer0))) ip |= 1u << 0;
    if (pending & (1u << static_cast<uint32_t>(retrops2::sched::IntcLine::Timer1))) ip |= 1u << 1;
    if (pending & (1u << static_cast<uint32_t>(retrops2::sched::IntcLine::Timer2))) ip |= 1u << 2;
    if (pending & (1u << static_cast<uint32_t>(retrops2::sched::IntcLine::VBlankStart))) ip |= 1u << 3;
    if (pending & (1u << static_cast<uint32_t>(retrops2::sched::IntcLine::VBlankEnd))) ip |= 1u << 4;
    return ip;
}

bool Emulator::init() {
    status_ = EmulatorStatus{};
    memory_.reset();
    intc_.reset();
    timers_.reset();
    vblank_.reset();
    clearTrace();
    status_.state = EmulatorState::Ready;
    return true;
}

bool Emulator::configureEeTimer(uint32_t idx, uint32_t compare, uint32_t mode) {
    return timers_.configure(idx, compare, mode);
}

uint32_t Emulator::eeTimerCount(uint32_t idx) const {
    return timers_.count(idx);
}

uint32_t Emulator::eeTimerMode(uint32_t idx) const {
    return timers_.mode(idx);
}

std::string Emulator::eeTimerStatusText() const {
    return timers_.statusText();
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
    clearTrace();
    lastRun_ = RunSummary{};
    memory_.clearMmioLog();
    intc_.reset();
    timers_.reset();
    vblank_.reset();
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
        traceDropped_ += trace_.size() - traceMax_;
        trace_.erase(trace_.begin(), trace_.begin() + (trace_.size() - traceMax_));
    }
}

void Emulator::clearTrace() {
    trace_.clear();
    traceDropped_ = 0;
}

void Emulator::setTraceMax(size_t maxItems) {
    if (maxItems < 16) maxItems = 16;
    if (maxItems > 65536) maxItems = 65536;
    traceMax_ = maxItems;
    if (trace_.size() > traceMax_) {
        const size_t excess = trace_.size() - traceMax_;
        traceDropped_ += excess;
        trace_.erase(trace_.begin(), trace_.begin() + static_cast<std::vector<TraceEntry>::difference_type>(excess));
    }
}

std::string Emulator::intcStatusText() const {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "intc_status=0x%04X intc_mask=0x%04X intc_pending=0x%04X\n",
        (unsigned)intc_.status(), (unsigned)intc_.mask(), (unsigned)intc_.pending());
    std::string out(buf);
    const uint16_t pending = intc_.pending();
    out += "intc_lines=";
    bool any = false;
    for (uint32_t line = 0; line < 16; ++line) {
        if (!(pending & (1u << line))) continue;
        if (any) out += ",";
        out += retrops2::sched::intcLineName(line);
        any = true;
    }
    if (!any) out += "none";
    out += "\n";
    return out;
}

uint8_t Emulator::eeInterruptPendingMask() const {
    return eeIpFromIntc(intc_.pending());
}

std::string Emulator::vBlankStatusText() const {
    return vblank_.statusText() + "\n" + intcStatusText();
}

std::string Emulator::schedulerStatusText() const {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "ee_ip=0x%02X\n", (unsigned)eeInterruptPendingMask());
    return std::string(buf) + vBlankStatusText();
}

std::vector<Emulator::TraceEntry> Emulator::lastTrace(size_t maxItems) const {
    if (maxItems >= trace_.size()) return trace_;
    const size_t start = trace_.size() - maxItems;
    return std::vector<TraceEntry>(trace_.begin() + static_cast<std::vector<TraceEntry>::difference_type>(start), trace_.end());
}

std::string Emulator::traceText(size_t maxItems, bool eventsOnly) const {
    char line[176];
    std::snprintf(line, sizeof(line), "trace_count=%u dropped=%u%s\n",
        (unsigned)trace_.size(), (unsigned)traceDropped_, eventsOnly ? " filter=events" : "");
    std::string out(line);
    std::vector<TraceEntry> entries;
    if (eventsOnly) {
        for (const auto& e : trace_) {
            if (isTraceEvent(e)) entries.push_back(e);
        }
        if (entries.size() > maxItems) {
            entries.erase(entries.begin(), entries.begin() + static_cast<std::vector<TraceEntry>::difference_type>(entries.size() - maxItems));
        }
    } else {
        entries = lastTrace(maxItems);
    }
    if (entries.empty()) {
        out += eventsOnly ? "(no matching trace events)\n" : "(no trace)\n";
        return out;
    }
    return out + traceEntriesText(entries, 0, entries.size());
}

std::string Emulator::traceExportText(size_t maxItems, bool eventsOnly) const {
    std::vector<TraceEntry> entries;
    entries.reserve(trace_.size());
    for (const auto& e : trace_) {
        if (!eventsOnly || isTraceEvent(e)) entries.push_back(e);
    }
    const size_t total = entries.size();
    const size_t shown = (maxItems == 0 || maxItems > total) ? total : maxItems;
    const size_t start = total - shown;
    char line[192];
    std::snprintf(line, sizeof(line), "trace_export count=%u shown=%u dropped=%u capacity=%u filter=%s\n",
        (unsigned)total, (unsigned)shown, (unsigned)traceDropped_, (unsigned)traceMax_,
        eventsOnly ? "events" : "all");
    std::string out(line);
    if (shown == 0) {
        out += "(no matching trace entries)\n";
        return out;
    }
    return out + traceEntriesText(entries, start, total);
}

int Emulator::stepEE(int steps) {
    if (steps <= 0) return 0;
    int done = 0;
    for (int i = 0; i < steps; ++i) {
        uint32_t pc = ee_.regs().pc;
        memory_.setDebugPc(pc);
        uint32_t instr = memory_.read32(pc);
        const uint64_t cyclesBefore = ee_.regs().cycles;
        ee_.setInterruptPending(eeIpFromIntc(intc_.pending()));
        auto r = ee_.step();
        const uint64_t stepCycles = ee_.regs().cycles - cyclesBefore;
        timers_.tick(stepCycles, intc_);
        vblank_.tick(stepCycles, intc_);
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
            // Exceptions (SYSCALL/BREAK/interrupts/RI delivered as vectors) are normal control flow.
            // Do not mark emulator state as an error; diagnostics can inspect the trace.
        } else {
            pushTrace(pc, instr, true, "");
        }
        done++;
    }
    return done;
}

int Emulator::runEEUntilError(int maxSteps) {
    return runEEDiagnostic(maxSteps, 1024).stepsExecuted;
}

void Emulator::setBreakpoint(uint32_t pc) {
    breakpoints_.clear();
    breakpoints_.push_back(pc);
}

void Emulator::addBreakpoint(uint32_t pc) {
    if (std::find(breakpoints_.begin(), breakpoints_.end(), pc) == breakpoints_.end()) {
        breakpoints_.push_back(pc);
    }
}

bool Emulator::removeBreakpoint(uint32_t pc) {
    auto it = std::find(breakpoints_.begin(), breakpoints_.end(), pc);
    if (it == breakpoints_.end()) return false;
    breakpoints_.erase(it);
    return true;
}

void Emulator::clearBreakpoint() {
    breakpoints_.clear();
}

uint32_t Emulator::breakpointPc() const {
    return breakpoints_.empty() ? 0u : breakpoints_.front();
}

std::string Emulator::breakpointsText() const {
    char line[64];
    std::string out;
    std::snprintf(line, sizeof(line), "breakpoint_count=%u\n", (unsigned)breakpoints_.size());
    out += line;
    for (uint32_t pc : breakpoints_) {
        std::snprintf(line, sizeof(line), "bp=0x%08X\n", (unsigned)pc);
        out += line;
    }
    if (breakpoints_.empty()) out += "(no breakpoints)\n";
    return out;
}

Emulator::RunSummary Emulator::runEEDiagnostic(int maxSteps, int traceEvery, bool stopOnException, uint64_t maxCycles) {
    RunSummary summary;
    summary.startPc = ee_.regs().pc;
    summary.lastPc = summary.startPc;
    if (maxSteps <= 0) {
        summary.stopReason = "no steps requested";
        lastRun_ = summary;
        return summary;
    }
    if (traceEvery <= 0) traceEvery = 1024;
    for (int i = 0; i < maxSteps; ++i) {
        const uint32_t pc = ee_.regs().pc;
        if (!breakpoints_.empty() && std::find(breakpoints_.begin(), breakpoints_.end(), pc) != breakpoints_.end()) {
            summary.lastPc = pc;
            summary.lastInstr = memory_.read32(pc);
            summary.stopReason = "breakpoint hit";
            pushTrace(pc, summary.lastInstr, true, "breakpoint");
            break;
        }
        memory_.setDebugPc(pc);
        const uint32_t instr = memory_.read32(pc);
        const uint64_t cyclesBefore = ee_.regs().cycles;
        ee_.setInterruptPending(eeIpFromIntc(intc_.pending()));
        auto r = ee_.step();
        const uint64_t stepCycles = ee_.regs().cycles - cyclesBefore;
        timers_.tick(stepCycles, intc_);
        vblank_.tick(stepCycles, intc_);
        summary.cyclesExecuted += stepCycles;
        const bool cycleBudgetReached = (maxCycles > 0 && summary.cyclesExecuted >= maxCycles);
        summary.lastPc = pc;
        summary.lastInstr = instr;
        if (!r.ok) {
            status_.state = EmulatorState::Error;
            status_.lastError = r.error;
            summary.stoppedOnError = true;
            summary.stopReason = r.error;
            pushTrace(pc, instr, false, r.error);
            break;
        }
        if (r.exceptionTaken) {
            summary.exceptions++;
            // Record first exception and then periodic ones so BIOS boot traces stay useful but bounded.
            if (summary.exceptions == 1 || (summary.exceptions % 256) == 0) {
                char note[48];
                std::snprintf(note, sizeof(note), "EXC %u -> 0x%08X", (unsigned)r.exceptionCode, (unsigned)ee_.regs().pc);
                pushTrace(pc, instr, true, note);
            }
            if (stopOnException) {
                summary.stepsExecuted++;
                summary.stopReason = "exception stop";
                pushTrace(pc, instr, true, "exception-stop");
                break;
            }
        } else if ((summary.stepsExecuted % traceEvery) == 0) {
            pushTrace(pc, instr, true, "run");
        }
        summary.stepsExecuted++;
        if (cycleBudgetReached) {
            summary.stopReason = "cycle budget reached";
            pushTrace(pc, instr, true, "cycle-stop");
            break;
        }
    }
    if (!summary.stoppedOnError && summary.stopReason.empty()) {
        if (summary.stepsExecuted >= maxSteps) {
            summary.reachedLimit = true;
            summary.stopReason = "step limit reached";
        } else {
            summary.stopReason = "stopped";
        }
    }
    lastRun_ = summary;
    return summary;
}

bool Emulator::loadElf(const std::string& path) {
    auto r = retrops2::loader::loadElf32IntoMemory(path, memory_);
    if (!r.success) {
        status_.state = EmulatorState::Error;
        status_.lastError = "ELF load failed: " + r.error;
        return false;
    }
    clearTrace();
    lastRun_ = RunSummary{};
    memory_.clearMmioLog();
    intc_.reset();
    timers_.reset();
    vblank_.reset();
    ee_.reset(r.entryPoint);
    status_.gamePath = path;
    status_.state = EmulatorState::GameLoaded;
    status_.lastError.clear();
    return true;
}

std::string Emulator::runSummaryText() const {
    char buf[384];
    std::snprintf(buf, sizeof(buf),
        "steps=%d cycles=%llu exceptions=%d stoppedOnError=%s reachedLimit=%s startPC=0x%08X lastPC=0x%08X lastInstr=0x%08X reason=%s",
        lastRun_.stepsExecuted,
        (unsigned long long)lastRun_.cyclesExecuted,
        lastRun_.exceptions,
        lastRun_.stoppedOnError ? "true" : "false",
        lastRun_.reachedLimit ? "true" : "false",
        (unsigned)lastRun_.startPc,
        (unsigned)lastRun_.lastPc,
        (unsigned)lastRun_.lastInstr,
        lastRun_.stopReason.c_str());
    return std::string(buf);
}

static const char* mmioName(uint32_t addr) {
    switch (addr & ~3u) {
        case 0x1000F000u: return "INTC_STAT";
        case 0x1000F010u: return "INTC_MASK";
        case 0x1000F130u: return "SIF_SB_SMFLG";
        case 0x1000F180u: return "SBUS_F180";
        case 0x1000F200u: return "SIF_MSMAIL";
        case 0x1000F210u: return "SIF_SMMAIL";
        case 0x1000F220u: return "SIF_MSFLAG";
        case 0x1000F230u: return "SIF_SMFLAG";
        case 0x1000F240u: return "SIF_CTRL";
        case 0x1000F260u: return "SIF_BD6";
        case 0x1000F430u: return "MCH_RICM";
        case 0x1000F440u: return "MCH_DRD";
        case 0x1000E000u: return "DMAC_CTRL";
        case 0x1000E010u: return "DMAC_STAT";
        case 0x1000E020u: return "DMAC_PCR";
        case 0x1000E030u: return "DMAC_SQWC";
        case 0x1000E040u: return "DMAC_RBSR";
        case 0x1000E050u: return "DMAC_RBOR";
        case 0x1000F520u: return "DMAC_ENABLER";
        case 0x1000F590u: return "DMAC_ENABLEW";
        case 0x10002000u: return "IPU_CMD";
        case 0x10002010u: return "IPU_CTRL";
        case 0x10002020u: return "IPU_BP";
        case 0x10002030u: return "IPU_TOP";
        case 0x10003000u: return "GIF_CTRL";
        case 0x10003010u: return "GIF_MODE";
        case 0x10003020u: return "GIF_STAT";
        case 0x10003040u: return "GIF_TAG0";
        case 0x10003050u: return "GIF_TAG1";
        case 0x10003060u: return "GIF_TAG2";
        case 0x10003070u: return "GIF_TAG3";
        case 0x10003080u: return "GIF_CNT";
        case 0x10003090u: return "GIF_P3CNT";
        case 0x100030A0u: return "GIF_P3TAG";
        case 0x10003C00u: return "VIF0_STAT";
        case 0x10003C10u: return "VIF0_FBRST";
        case 0x10003C20u: return "VIF0_ERR";
        case 0x10003C30u: return "VIF0_MARK";
        case 0x10003C40u: return "VIF0_CYCLE";
        case 0x10003C50u: return "VIF0_MODE";
        case 0x10003C80u: return "VIF1_STAT";
        case 0x10003C90u: return "VIF1_FBRST";
        case 0x10003CA0u: return "VIF1_ERR";
        case 0x10003CB0u: return "VIF1_MARK";
        case 0x10003CC0u: return "VIF1_CYCLE";
        case 0x10003CD0u: return "VIF1_MODE";
        case 0x12000000u: return "GS_PMODE";
        case 0x12000020u: return "GS_SMODE1";
        case 0x12000030u: return "GS_SMODE2";
        case 0x12000040u: return "GS_SRFSH";
        case 0x12000050u: return "GS_SYNCH1";
        case 0x12000060u: return "GS_SYNCH2";
        case 0x12000070u: return "GS_SYNCV";
        case 0x12001000u: return "GS_CSR";
        case 0x12001010u: return "GS_IMR";
        case 0x12001020u: return "GS_BUSDIR";
        case 0x12001030u: return "GS_SIGLBLID";
        default: break;
    }
    // Timers
    if (addr >= 0x10000000u && addr <= 0x10001FFFu) {
        static char tbuf[16];
        const uint32_t idx = (addr - 0x10000000u) / 0x800u;
        const uint32_t reg = (addr - 0x10000000u) % 0x800u;
        const char* r = (reg==0x00)?"COUNT":(reg==0x10)?"MODE":(reg==0x20)?"COMP":(reg==0x30)?"HOLD":"REG";
        std::snprintf(tbuf, sizeof(tbuf), "T%u_%s", (unsigned)idx, r);
        return tbuf;
    }
    // DMAC channels (VIF0,VIF1,GIFfromIPU,IPUto,IPUfrom,SIF0,SIF1,SIF2,SPRfrom,SPRto etc.)
    if (addr >= 0x10008000u && addr <= 0x1000DFFFu) {
        static char dbuf[20];
        const uint32_t off = addr - 0x10008000u;
        const uint32_t ch = off / 0x1000u;
        const uint32_t reg = off % 0x1000u;
        const char* r = (reg==0x00)?"CHCR":(reg==0x10)?"MADR":(reg==0x20)?"QWC":(reg==0x30)?"TADR":
                        (reg==0x40)?"ASR0":(reg==0x50)?"ASR1":(reg==0x80)?"SADR":"REG";
        std::snprintf(dbuf, sizeof(dbuf), "DMA%u_%s", (unsigned)ch, r);
        return dbuf;
    }
    return nullptr;
}

std::string Emulator::cpuStateText() const {
    char buf[320];
    std::snprintf(buf, sizeof(buf),
        "pc=0x%08X ra=0x%08X sp=0x%08X gp=0x%08X v0=0x%08X v1=0x%08X a0=0x%08X a1=0x%08X sr=0x%08X cause=0x%08X epc=0x%08X",
        (unsigned)ee_.regs().pc,
        (unsigned)eeReg(31), (unsigned)eeReg(29), (unsigned)eeReg(28),
        (unsigned)eeReg(2), (unsigned)eeReg(3),
        (unsigned)eeReg(4), (unsigned)eeReg(5),
        (unsigned)ee_.regs().cop0[12], (unsigned)ee_.regs().cop0[13], (unsigned)ee_.regs().cop0[14]);
    return std::string(buf);
}

std::string Emulator::bootDiagnosticReport(size_t maxMmioItems) const {
    std::string out;
    out += runSummaryText();
    out += "\n";
    out += cpuStateText();
    out += "\n";
    out += mmioLogText(maxMmioItems);
    return out;
}

std::string Emulator::runDiagnosticAndReport(int maxSteps, size_t maxMmioItems, int traceEvery, bool stopOnException, uint64_t maxCycles) {
    setMmioLogging(true);
    clearMmioLog();
    (void)runEEDiagnostic(maxSteps, traceEvery, stopOnException, maxCycles);
    return bootDiagnosticReport(maxMmioItems);
}

std::string Emulator::runBiosDiagnosticAndReport(int maxSteps, size_t maxMmioItems, int traceEvery, bool stopOnException, uint64_t maxCycles) {
    return runDiagnosticAndReport(maxSteps, maxMmioItems, traceEvery, stopOnException, maxCycles);
}

std::string Emulator::runElfDiagnosticAndReport(const std::string& path, int maxSteps, size_t maxMmioItems, int traceEvery, bool stopOnException, uint64_t maxCycles) {
    if (!loadElf(path)) {
        std::string out = "ELF load failed: " + status_.lastError + "\n";
        out += bootDiagnosticReport(maxMmioItems);
        return out;
    }
    return runDiagnosticAndReport(maxSteps, maxMmioItems, traceEvery, stopOnException, maxCycles);
}

size_t Emulator::mmioUnknownCount() const {
    const auto& log = memory_.mmioLog();
    return static_cast<size_t>(std::count_if(log.begin(), log.end(), [](const auto& a){ return !a.known; }));
}

std::string Emulator::mmioStatisticsText() const {
    const size_t total = memory_.mmioLog().size();
    const size_t unknown = mmioUnknownCount();
    char line[200];
    std::snprintf(line, sizeof(line), "mmio_count=%u known=%u unknown=%u dropped=%u\n",
        (unsigned)total, (unsigned)(total - unknown), (unsigned)unknown, (unsigned)memory_.mmioLogDropped());
    return std::string(line);
}

std::string Emulator::mmioLogText(size_t maxItems, bool knownOnly) const {
    const auto& log = memory_.mmioLog();
    std::vector<const retrops2::memory::MmioAccess*> filtered;
    filtered.reserve(log.size());
    for (const auto& a : log) {
        if (!knownOnly || a.known) filtered.push_back(&a);
    }

    std::string out;
    char line[200];
    if (knownOnly) {
        const size_t detailShown = filtered.size() < maxItems ? filtered.size() : maxItems;
        std::snprintf(line, sizeof(line), "mmio_count=%u known=%u shown=%u dropped=%u\n",
            (unsigned)log.size(), (unsigned)filtered.size(), (unsigned)detailShown, (unsigned)memory_.mmioLogDropped());
    } else {
        std::snprintf(line, sizeof(line), "mmio_count=%u dropped=%u\n",
            (unsigned)log.size(), (unsigned)memory_.mmioLogDropped());
    }
    out += line;

    const size_t total = filtered.size();
    const size_t start = (total > maxItems) ? (total - maxItems) : 0;

    // Top accessed MMIO addresses (helps identify BIOS polling loops).
    struct TopKey { uint32_t addr; bool write; };
    struct TopVal { uint32_t count; std::string name; };
    std::vector<std::pair<TopKey, TopVal>> tops;
    // small N log; linear scan is fine.
    for (const auto* ptr : filtered) {
        const auto& a = *ptr;
        bool found = false;
        for (auto& kv : tops) {
            if (kv.first.addr == a.address && kv.first.write == a.write) {
                kv.second.count++;
                found = true;
                break;
            }
        }
        if (!found) {
            const char* nm = mmioName(a.address);
            tops.push_back({{a.address, a.write}, {1u, nm ? std::string(nm) : std::string()}});
        }
    }
    std::sort(tops.begin(), tops.end(), [](const auto& a, const auto& b){ return a.second.count > b.second.count; });
    const size_t topN = tops.size() < 5 ? tops.size() : 5;
    if (topN > 0) {
        out += "mmio_top:\n";
        for (size_t i = 0; i < topN; ++i) {
            const auto& kv = tops[i];
            if (!kv.second.name.empty()) {
                std::snprintf(line, sizeof(line), "  %s %s x%u\n", kv.first.write ? "WR" : "RD", kv.second.name.c_str(), (unsigned)kv.second.count);
            } else {
                std::snprintf(line, sizeof(line), "  %s 0x%08X x%u\n", kv.first.write ? "WR" : "RD", (unsigned)kv.first.addr, (unsigned)kv.second.count);
            }
            out += line;
        }
    }

    for (size_t i = start; i < total; ++i) {
        const auto& a = *filtered[i];
        const char* name = mmioName(a.address);
        if (name) {
            std::snprintf(line, sizeof(line), "%s %s pc=0x%08X addr=0x%08X (%s) size=%u value=0x%08X\n",
                a.known ? "K" : "U",
                a.write ? "WR" : "RD",
                (unsigned)a.pc, (unsigned)a.address, name, (unsigned)a.size, (unsigned)a.value);
        } else {
            std::snprintf(line, sizeof(line), "%s %s pc=0x%08X addr=0x%08X size=%u value=0x%08X\n",
                a.known ? "K" : "U",
                a.write ? "WR" : "RD",
                (unsigned)a.pc, (unsigned)a.address, (unsigned)a.size, (unsigned)a.value);
        }
        out += line;
    }
    if (total == 0) {
        out += knownOnly ? "(no known MMIO accesses recorded)\n" : "(no unmapped/MMIO accesses recorded)\n";
    }
    return out;
}

EmulatorStatus Emulator::status() const { return status_; }

} // namespace retrops2::system
