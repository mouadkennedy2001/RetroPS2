#ifndef RETROPS2_SCHEDULER_INTERRUPT_CONTROLLER_H
#define RETROPS2_SCHEDULER_INTERRUPT_CONTROLLER_H

#include <cstdint>
#include <array>
#include <string>

namespace retrops2::sched {

// PS2 EE INTC line numbers (status/mask bit positions). Only the lines modeled
// below generate events; other lines are recorded in status/mask for diagnostics.
enum class IntcLine : uint32_t {
    Gs = 0,
    Sbus = 1,
    VBlankStart = 2,
    VBlankEnd = 3,
    Vif0 = 4,
    Vif1 = 5,
    Vu0 = 6,
    Vu1 = 7,
    Ipu = 8,
    Timer0 = 9,
    Timer1 = 10,
    Timer2 = 11,
    Timer3 = 12,
    Sfifo = 13,
    Vu0Watchdog = 14
    // line 15 is reserved / unused on PS2 EE INTC
};

// Human-readable name for an INTC line (0..15); "Invalid" for >= 16.
const char* intcLineName(uint32_t line);

// Minimal interrupt controller model: status (raised lines) + mask.
// pending() = status & mask. Not a full PS2 INTC implementation.
class InterruptController {
public:
    void reset();

    void raise(uint32_t line);
    void acknowledge(uint32_t line); // clear a single line
    void acknowledgeMask(uint16_t bits) { status_ = static_cast<uint16_t>(status_ & ~bits); }
    void setMask(uint16_t mask) { mask_ = mask; }
    void toggleMask(uint16_t bits) { mask_ = static_cast<uint16_t>(mask_ ^ bits); }

    uint16_t status() const { return status_; }
    uint16_t mask() const { return mask_; }
    uint16_t pending() const { return static_cast<uint16_t>(status_ & mask_); }
    bool isPending(uint32_t line) const;

private:
    uint16_t status_ = 0;
    uint16_t mask_ = 0;
};

// Simplified EE timer model (3 channels). Each enabled timer increments by
// EE cycles divided by the CLKS prescaler (1/1, 1/16, 1/256, 1/1024).
// On compare match it sets CMPE (and IRQ if enabled); counter overflow sets COF.
// Not a full PS2 timer implementation (no gate/source selection yet).
enum TimerModeFlags : uint32_t {
    TimerEnabled = 1u << 0,       // legacy simplified enable bit
    TimerIrqOnTarget = 1u << 1,   // legacy simplified IRQ bit
    TimerResetOnTarget = 1u << 2, // legacy simplified reset bit
    TimerClksShift = 2,           // PS2 CLKS bits [3:2]: 1, 1/16, 1/256, 1/1024
    TimerZret = 1u << 6,          // reset counter on compare/overflow
    TimerCue = 1u << 7,           // counter enable
    TimerCmpe = 1u << 8,          // compare-match interrupt enable
    TimerCof = 1u << 10,          // counter overflow flag (readback)
    TimerCmpeFlag = 1u << 11      // compare-match flag (readback)
};

struct TimerChannel {
    uint32_t count = 0;
    uint32_t compare = 0;
    uint32_t mode = 0; // raw mode register value (status flags masked out)
    bool targetReached = false;
    bool counterOverflow = false;
    uint64_t prescaleAccum = 0;
};

class Timers {
public:
    static constexpr uint32_t NUM_TIMERS = 3;

    void reset();

    bool configure(uint32_t idx, uint32_t compare, uint32_t mode);
    void tick(uint64_t eeCycles, InterruptController& intc);

    uint32_t count(uint32_t idx) const;
    uint32_t compare(uint32_t idx) const;
    uint32_t mode(uint32_t idx) const;
    bool targetReached(uint32_t idx) const;
    void acknowledge(uint32_t idx); // clear the target flag (does not clear INTC)
    std::string statusText() const;

    // MMIO access (simplified). Supports T0/T1/T2 at 0x10000000/0x10000800/0x10001000.
    bool mmioRead(uint32_t phys, uint32_t& value) const;
    bool mmioWrite(uint32_t phys, uint32_t value);

private:
    std::array<TimerChannel, NUM_TIMERS> channels_{};
    static uint32_t lineFor(uint32_t idx) { return static_cast<uint32_t>(IntcLine::Timer0) + idx; }
};

// Simplified cycle-driven VBlank event source for diagnostic runs.
// Raises INTC VBlankStart (line 2) once per frame period and VBlankEnd
// (line 3) after the configured end delay. Disabled by default so existing
// diagnostic runs stay deterministic. This is a configurable diagnostic
// clock, NOT cycle-accurate video timing (no GS/CRT mode modeling).
class VBlankSource {
public:
    // ~147.456 MHz EE / 60 Hz; diagnostic default only.
    static constexpr uint64_t kDefaultFrameCycles = 2457600ull;
    static constexpr uint64_t kDefaultEndDelayCycles = 245760ull; // ~1/10 frame
    static constexpr uint64_t kMinFrameCycles = 1024ull;
    static constexpr uint64_t kMaxFrameCycles = 1ull << 30;

    void reset(); // clears runtime counters only; keeps enabled/period settings
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool enabled() const { return enabled_; }
    void setFrameCycles(uint64_t cycles);
    uint64_t frameCycles() const { return frameCycles_; }
    void setEndDelayCycles(uint64_t cycles);
    uint64_t endDelayCycles() const { return endDelay_; }

    // Returns the number of VBlankStart events generated in this call.
    uint32_t tick(uint64_t eeCycles, InterruptController& intc);

    uint64_t frameCount() const { return frameCount_; }
    uint64_t cyclesIntoFrame() const { return framePos_; }
    std::string statusText() const;

private:
    bool enabled_ = false;
    uint64_t frameCycles_ = kDefaultFrameCycles;
    uint64_t endDelay_ = kDefaultEndDelayCycles;
    uint64_t framePos_ = 0;
    uint64_t frameCount_ = 0;
    bool endFired_ = false;
};

} // namespace retrops2::sched

#endif
