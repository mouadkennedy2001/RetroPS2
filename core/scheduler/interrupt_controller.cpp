#include "core/scheduler/interrupt_controller.h"
#include <algorithm>
#include <cstdio>

namespace retrops2::sched {

const char* intcLineName(uint32_t line) {
    switch (line) {
        case 0:  return "GS";
        case 1:  return "SBUS";
        case 2:  return "VBLANK_START";
        case 3:  return "VBLANK_END";
        case 4:  return "VIF0";
        case 5:  return "VIF1";
        case 6:  return "VU0";
        case 7:  return "VU1";
        case 8:  return "IPU";
        case 9:  return "TIMER0";
        case 10: return "TIMER1";
        case 11: return "TIMER2";
        case 12: return "TIMER3";
        case 13: return "SFIFO";
        case 14: return "VU0_WATCHDOG";
        case 15: return "RESERVED15";
        default: return "Invalid";
    }
}

void InterruptController::reset() {
    status_ = 0;
    mask_ = 0;
}

void InterruptController::raise(uint32_t line) {
    if (line >= 16) return;
    status_ = static_cast<uint16_t>(status_ | (1u << line));
}

void InterruptController::acknowledge(uint32_t line) {
    if (line >= 16) return;
    status_ = static_cast<uint16_t>(status_ & ~(1u << line));
}

bool InterruptController::isPending(uint32_t line) const {
    if (line >= 16) return false;
    return (pending() & (1u << line)) != 0;
}

void Timers::reset() {
    channels_.fill(TimerChannel{});
}

static inline bool legacyMode(uint32_t mode) {
    // Legacy simplified API uses bits 0/1 for enable/IRQ and bit 2 for reset.
    return (mode & (TimerEnabled | TimerIrqOnTarget)) != 0;
}
static inline bool modeEnabled(uint32_t mode) {
    // Legacy simplified bit0 or PS2 CUE bit7.
    return (mode & TimerEnabled) != 0 || (mode & TimerCue) != 0;
}
static inline bool modeIrqOnTarget(uint32_t mode) {
    // Legacy simplified bit1 or PS2 CMPE bit8.
    return (mode & TimerIrqOnTarget) != 0 || (mode & TimerCmpe) != 0;
}
static inline bool modeResetOnTarget(uint32_t mode) {
    // Legacy simplified bit2 (with no prescaler) or PS2 ZRET bit6.
    if (legacyMode(mode)) return (mode & TimerResetOnTarget) != 0;
    return (mode & TimerZret) != 0;
}

static inline uint32_t modePrescaler(uint32_t mode) {
    if (legacyMode(mode)) return 1u; // keep legacy 1:1 ticking
    const uint32_t clks = (mode >> TimerClksShift) & 3u;
    static constexpr uint32_t divisors[4] = { 1u, 16u, 256u, 1024u };
    return divisors[clks];
}

bool Timers::configure(uint32_t idx, uint32_t compare, uint32_t mode) {
    if (idx >= NUM_TIMERS) return false;
    TimerChannel& ch = channels_[idx];
    ch.compare = compare;
    ch.mode = mode & ~(TimerCof | TimerCmpeFlag);
    ch.count = 0;
    ch.targetReached = false;
    ch.counterOverflow = false;
    ch.prescaleAccum = 0;
    return true;
}

void Timers::tick(uint64_t eeCycles, InterruptController& intc) {
    if (eeCycles == 0) return;
    for (uint32_t i = 0; i < NUM_TIMERS; ++i) {
        TimerChannel& ch = channels_[i];
        if (!modeEnabled(ch.mode)) continue;
        const uint32_t divisor = modePrescaler(ch.mode);
        ch.prescaleAccum += eeCycles;
        const uint64_t effective = ch.prescaleAccum / divisor;
        ch.prescaleAccum %= divisor;
        if (effective == 0) continue;

        const uint64_t next = static_cast<uint64_t>(ch.count) + effective;
        const bool crossedCompare = (ch.compare != 0) && (ch.count < ch.compare) && (next >= ch.compare);
        if (next > 0xFFFFFFFFull) ch.counterOverflow = true;

        if (modeResetOnTarget(ch.mode) && ch.compare != 0 && (crossedCompare || ch.counterOverflow)) {
            ch.count = static_cast<uint32_t>(next % ch.compare);
        } else {
            ch.count = static_cast<uint32_t>(next);
        }
        if (crossedCompare) {
            ch.targetReached = true;
            if (modeIrqOnTarget(ch.mode)) {
                intc.raise(lineFor(i));
            }
        }
    }
}

uint32_t Timers::count(uint32_t idx) const {
    return idx < NUM_TIMERS ? channels_[idx].count : 0;
}

uint32_t Timers::compare(uint32_t idx) const {
    return idx < NUM_TIMERS ? channels_[idx].compare : 0;
}

uint32_t Timers::mode(uint32_t idx) const {
    return idx < NUM_TIMERS ? channels_[idx].mode : 0;
}

bool Timers::targetReached(uint32_t idx) const {
    return idx < NUM_TIMERS ? channels_[idx].targetReached : false;
}

void Timers::acknowledge(uint32_t idx) {
    if (idx < NUM_TIMERS) channels_[idx].targetReached = false;
}

std::string Timers::statusText() const {
    std::string out;
    char line[192];
    for (uint32_t i = 0; i < NUM_TIMERS; ++i) {
        const TimerChannel& ch = channels_[i];
        std::snprintf(line, sizeof(line),
            "t%u count=0x%08X compare=0x%08X mode=0x%04X target=%d overflow=%d intc_line=%u\n",
            (unsigned)i, (unsigned)ch.count, (unsigned)ch.compare, (unsigned)(ch.mode & 0xFFFFu),
            ch.targetReached ? 1 : 0, ch.counterOverflow ? 1 : 0,
            (unsigned)lineFor(i));
        out += line;
    }
    return out;
}

static bool decodeTimerReg(uint32_t phys, uint32_t& idx, uint32_t& reg) {
    if (phys < 0x10000000u || phys > 0x10001FFFu) return false;
    const uint32_t off = phys - 0x10000000u;
    idx = off / 0x800u; // 0=T0,1=T1,2=T2,3=T3
    reg = off % 0x800u;
    if (idx >= Timers::NUM_TIMERS) return false; // model T0-T2 for now
    return (reg == 0x0u || reg == 0x10u || reg == 0x20u || reg == 0x30u);
}

bool Timers::mmioRead(uint32_t phys, uint32_t& value) const {
    uint32_t idx=0, reg=0;
    if (!decodeTimerReg(phys, idx, reg)) return false;
    const TimerChannel& ch = channels_[idx];
    switch (reg) {
        case 0x00: value = ch.count; return true;
        case 0x10:
            value = ch.mode
                  | (ch.counterOverflow ? TimerCof : 0u)
                  | (ch.targetReached ? TimerCmpeFlag : 0u);
            return true;
        case 0x20: value = ch.compare; return true;
        case 0x30: value = 0; return true; // HOLD (not modeled)
        default: return false;
    }
}

bool Timers::mmioWrite(uint32_t phys, uint32_t value) {
    uint32_t idx=0, reg=0;
    if (!decodeTimerReg(phys, idx, reg)) return false;
    TimerChannel& ch = channels_[idx];
    switch (reg) {
        case 0x00: ch.count = value; return true;
        case 0x10:
            // Writing MODE clears COF/CMPE flags on real HW (bits 10/11).
            ch.mode = value & ~(TimerCof | TimerCmpeFlag);
            ch.targetReached = false;
            ch.counterOverflow = false;
            return true;
        case 0x20: ch.compare = value; return true;
        case 0x30: return true; // HOLD ignored
        default: return false;
    }
}

void VBlankSource::reset() {
    framePos_ = 0;
    frameCount_ = 0;
    endFired_ = false;
}

void VBlankSource::setFrameCycles(uint64_t cycles) {
    frameCycles_ = std::min(std::max(cycles, kMinFrameCycles), kMaxFrameCycles);
    if (endDelay_ >= frameCycles_) endDelay_ = frameCycles_ - 1;
    if (framePos_ >= frameCycles_) framePos_ = frameCycles_ - 1;
    if (endFired_ && endDelay_ > framePos_) endFired_ = false;
}

void VBlankSource::setEndDelayCycles(uint64_t cycles) {
    endDelay_ = std::min(std::max<uint64_t>(cycles, 1), frameCycles_ - 1);
    if (endFired_ && endDelay_ > framePos_) endFired_ = false;
}

uint32_t VBlankSource::tick(uint64_t eeCycles, InterruptController& intc) {
    if (!enabled_ || eeCycles == 0) return 0;
    uint64_t remaining = eeCycles;
    uint32_t starts = 0;
    while (remaining > 0) {
        const uint64_t boundary = (!endFired_ && framePos_ < endDelay_) ? endDelay_ : frameCycles_;
        const uint64_t step = std::min(remaining, boundary - framePos_);
        framePos_ += step;
        remaining -= step;
        if (framePos_ == boundary) {
            if (boundary == frameCycles_) {
                intc.raise(static_cast<uint32_t>(IntcLine::VBlankStart));
                ++frameCount_;
                framePos_ = 0;
                endFired_ = false;
                ++starts;
            } else {
                intc.raise(static_cast<uint32_t>(IntcLine::VBlankEnd));
                endFired_ = true;
            }
        }
    }
    return starts;
}

std::string VBlankSource::statusText() const {
    char buf[256];
    const uint16_t startBit = static_cast<uint16_t>(1u << static_cast<uint32_t>(IntcLine::VBlankStart));
    const uint16_t endBit = static_cast<uint16_t>(1u << static_cast<uint32_t>(IntcLine::VBlankEnd));
    std::snprintf(buf, sizeof(buf),
        "vblank enabled=%d frame_cycles=%llu end_delay=%llu frames=%llu phase=%llu start_mask=0x%04X end_mask=0x%04X",
        enabled_ ? 1 : 0,
        (unsigned long long)frameCycles_, (unsigned long long)endDelay_,
        (unsigned long long)frameCount_, (unsigned long long)framePos_,
        (unsigned)startBit, (unsigned)endBit);
    return std::string(buf);
}

} // namespace retrops2::sched
