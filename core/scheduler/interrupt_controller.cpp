#include "core/scheduler/interrupt_controller.h"

namespace retrops2::sched {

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

static inline bool modeEnabled(uint32_t mode) {
    // Legacy simplified bit0 or PS2 CUE bit7.
    return (mode & TimerEnabled) != 0 || (mode & (1u << 7)) != 0;
}
static inline bool modeIrqOnTarget(uint32_t mode) {
    // Legacy simplified bit1 or PS2 CMPE bit8.
    return (mode & TimerIrqOnTarget) != 0 || (mode & (1u << 8)) != 0;
}
static inline bool modeResetOnTarget(uint32_t mode) {
    // Legacy simplified bit2 or PS2 ZRET bit6.
    return (mode & TimerResetOnTarget) != 0 || (mode & (1u << 6)) != 0;
}

bool Timers::configure(uint32_t idx, uint32_t compare, uint32_t mode) {
    if (idx >= NUM_TIMERS) return false;
    TimerChannel& ch = channels_[idx];
    ch.compare = compare;
    ch.mode = mode;
    ch.count = 0;
    ch.targetReached = false;
    return true;
}

void Timers::tick(uint64_t eeCycles, InterruptController& intc) {
    if (eeCycles == 0) return;
    for (uint32_t i = 0; i < NUM_TIMERS; ++i) {
        TimerChannel& ch = channels_[i];
        if (!modeEnabled(ch.mode)) continue;
        if (ch.compare == 0) continue; // no target configured
        const uint64_t next = static_cast<uint64_t>(ch.count) + eeCycles;
        if (next < ch.compare) {
            ch.count = static_cast<uint32_t>(next);
            continue;
        }
        // Target reached.
        if (modeResetOnTarget(ch.mode)) {
            ch.count = static_cast<uint32_t>((next - ch.compare) % ch.compare);
        } else {
            ch.count = static_cast<uint32_t>(next);
        }
        ch.targetReached = true;
        if (modeIrqOnTarget(ch.mode)) {
            intc.raise(lineFor(i));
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
        case 0x10: value = ch.mode; return true;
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
            ch.mode = value;
            // Writing MODE clears compare/overflow flags on real HW (bits 10/11). Keep simplified.
            ch.targetReached = false;
            return true;
        case 0x20: ch.compare = value; return true;
        case 0x30: return true; // HOLD ignored
        default: return false;
    }
}

} // namespace retrops2::sched
