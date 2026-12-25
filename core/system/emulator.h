#ifndef RETROPS2_SYSTEM_EMULATOR_H
#define RETROPS2_SYSTEM_EMULATOR_H

#include <string>
#include <cstdint>
#include <vector>
#include <memory>
#include "core/memory/memory.h"
#include "core/ee/ee_interpreter.h"
#include "core/scheduler/interrupt_controller.h"
#include "loader/elf_loader.h"

namespace retrops2::system {

enum class EmulatorState {
    Uninitialized,
    Ready,
    BiosLoaded,
    GameLoaded,
    Running,
    Paused,
    Error
};

struct EmulatorStatus {
    EmulatorState state = EmulatorState::Uninitialized;
    std::string lastError;
    std::string biosPath;
    std::string gamePath;
    float fps = 0.0f;
    float speedPercent = 0.0f;
};

// Central emulator facade. This owns subsystem lifecycle.
// IMPORTANT: This is an early skeleton. It does not execute PS2 code yet.
class Emulator {
public:
    Emulator();
    ~Emulator();

    bool init();
    void shutdown();

    bool loadBios(const std::string& path);
    bool loadBiosFromFile(const std::string& path); // alias for clarity
    bool loadGame(const std::string& isoPath);

    bool start();   // returns false until core execution is implemented
    void pause();
    void resume();
    void reset();
    void stop();

    // Diagnostic stepping (real execution of currently implemented EE subset).
    // Not a full PS2 boot. Returns number of steps executed.
    int stepEE(int steps);

    struct RunSummary {
        int stepsExecuted = 0;
        uint64_t cyclesExecuted = 0;
        int exceptions = 0;
        bool stoppedOnError = false;
        bool reachedLimit = false;
        uint32_t startPc = 0;
        uint32_t lastPc = 0;
        uint32_t lastInstr = 0;
        std::string stopReason;
    };

    // Run until error or maxSteps. Returns steps executed. Stops on first error.
    int runEEUntilError(int maxSteps);

    // Richer diagnostic run for BIOS/ELF boot probing. Records periodic trace entries.
    // maxCycles=0 disables the cycle budget. A step that crosses the budget is
    // still completed (instructions are atomic); the run then stops cleanly.
    RunSummary runEEDiagnostic(int maxSteps, int traceEvery = 4096, bool stopOnException = false, uint64_t maxCycles = 0);

    // Debug/bring-up helpers (Stage 3 diagnostics).
    // setBreakpoint() replaces the list with a single PC (legacy convenience).
    void setBreakpoint(uint32_t pc);
    void addBreakpoint(uint32_t pc);
    bool removeBreakpoint(uint32_t pc);
    void clearBreakpoint();
    bool hasBreakpoint() const { return !breakpoints_.empty(); }
    uint32_t breakpointPc() const; // first breakpoint, or 0 when none
    size_t breakpointCount() const { return breakpoints_.size(); }
    std::vector<uint32_t> breakpoints() const { return breakpoints_; }
    std::string breakpointsText() const;

    // Load an ELF (homebrew diagnostic path) and set PC to entry.
    bool loadElf(const std::string& path);

    uint32_t eePc() const { return ee_.regs().pc; }
    uint32_t eeReg(uint32_t idx) const { return ee_.regs().gpr[idx & 31]; }
    uint32_t eeCop0(uint32_t idx) const { return ee_.regs().cop0[idx & 31]; }

    // Interrupt controller / timers (simplified model, see core/scheduler).
    bool configureEeTimer(uint32_t idx, uint32_t compare, uint32_t mode);
    uint32_t eeTimerCount(uint32_t idx) const;
    uint32_t eeTimerMode(uint32_t idx) const;
    std::string eeTimerStatusText() const;
    uint16_t intcStatus() const { return intc_.status(); }
    uint16_t intcMask() const { return intc_.mask(); }
    uint16_t intcPending() const { return intc_.pending(); }
    void intcSetMask(uint16_t mask) { intc_.setMask(mask); }
    void intcRaise(uint32_t line) { intc_.raise(line); }
    void intcAcknowledge(uint32_t line) { intc_.acknowledge(line); }
    std::string intcStatusText() const;
    // Simplified INTC -> EE Cause.IP diagnostic mask (timers: IP0..2, VBlank: IP3..4).
    uint8_t eeInterruptPendingMask() const;
    std::string schedulerStatusText() const;

    // Simplified automatic VBlank interrupt source (disabled by default).
    // Drives INTC lines 2/3 from EE cycles during diagnostic runs; see docs/VBLANK_DIAGNOSTICS.md.
    void setVBlankEnabled(bool enabled) { vblank_.setEnabled(enabled); }
    bool vBlankEnabled() const { return vblank_.enabled(); }
    void setVBlankFrameCycles(uint64_t cycles) { vblank_.setFrameCycles(cycles); }
    uint64_t vBlankFrameCycles() const { return vblank_.frameCycles(); }
    void setVBlankEndDelayCycles(uint64_t cycles) { vblank_.setEndDelayCycles(cycles); }
    uint64_t vBlankEndDelayCycles() const { return vblank_.endDelayCycles(); }
    uint64_t vBlankFrameCount() const { return vblank_.frameCount(); }
    std::string vBlankStatusText() const;

    struct TraceEntry { uint32_t pc; uint32_t instr; bool ok; char note[48]; };
    std::vector<TraceEntry> lastTrace(size_t maxItems = 64) const;
    // Long-run trace controls (Stage 3 diagnostics).
    void clearTrace();
    void setTraceMax(size_t maxItems);
    size_t traceMax() const { return traceMax_; }
    size_t traceEntryCount() const { return trace_.size(); }
    size_t traceDroppedCount() const { return traceDropped_; }
    // eventsOnly=true keeps errors and notable events (exceptions/breakpoints/stops), skipping plain "run" entries.
    std::string traceText(size_t maxItems = 16, bool eventsOnly = false) const;
    // Export retained trace entries (bounded by traceMax_); maxItems=0 exports all retained entries.
    std::string traceExportText(size_t maxItems = 0, bool eventsOnly = false) const;

    const RunSummary& lastRunSummary() const { return lastRun_; }
    std::string runSummaryText() const;
    std::string cpuStateText() const;

    // MMIO/unmapped access diagnostics (for BIOS boot-path bring-up).
    void setMmioLogging(bool enabled) { memory_.setMmioLogging(enabled); }
    void clearMmioLog() { memory_.clearMmioLog(); }
    size_t mmioAccessCount() const { return memory_.mmioLog().size(); }
    size_t mmioUnknownCount() const;
    // knownOnly=true hides unknown/unmapped accesses from the top summary and detail lines.
    std::string mmioLogText(size_t maxItems = 64, bool knownOnly = false) const;
    std::string mmioStatisticsText() const;
    std::string bootDiagnosticReport(size_t maxMmioItems = 16) const;
    // Convenience for boot/ELF bring-up: enables MMIO logging, clears old log, runs, returns report.
    std::string runDiagnosticAndReport(int maxSteps, size_t maxMmioItems = 16, int traceEvery = 4096, bool stopOnException = false, uint64_t maxCycles = 0);
    std::string runBiosDiagnosticAndReport(int maxSteps, size_t maxMmioItems = 16, int traceEvery = 4096, bool stopOnException = false, uint64_t maxCycles = 0);
    // Load ELF then run diagnostic report (Stage 3 homebrew/diagnostic path).
    std::string runElfDiagnosticAndReport(const std::string& path, int maxSteps, size_t maxMmioItems = 16, int traceEvery = 4096, bool stopOnException = false, uint64_t maxCycles = 0);

    EmulatorStatus status() const;

private:
    void pushTrace(uint32_t pc, uint32_t instr, bool ok, const std::string& note);

    EmulatorStatus status_;
    retrops2::memory::Memory memory_;
    retrops2::ee::EEInterpreter ee_;
    retrops2::sched::InterruptController intc_;
    retrops2::sched::Timers timers_;
    retrops2::sched::VBlankSource vblank_;
    std::vector<TraceEntry> trace_;
    size_t traceMax_ = 256;
    size_t traceDropped_ = 0;
    RunSummary lastRun_{};
    std::unique_ptr<retrops2::memory::IMmioHandler> intcMmio_;
    std::vector<uint32_t> breakpoints_;
};

} // namespace retrops2::system

#endif