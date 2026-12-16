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
        if ((ch.mode & TimerEnabled) == 0) continue;
        if (ch.compare == 0) continue; // no target configured
        const uint64_t next = static_cast<uint64_t>(ch.count) + eeCycles;
        if (next < ch.compare) {
            ch.count = static_cast<uint32_t>(next);
            continue;
        }
        // Target reached.
        if (ch.mode & TimerResetOnTarget) {
            ch.count = static_cast<uint32_t>((next - ch.compare) % ch.compare);
        } else {
            ch.count = static_cast<uint32_t>(next);
        }
        ch.targetReached = true;
        if (ch.mode & TimerIrqOnTarget) {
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

} // namespace retrops2::sched
