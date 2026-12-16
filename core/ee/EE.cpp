#include "core/ee/EE.h"
#include <cstring>

namespace retrops2 {

EE::EE() : interruptEnabled_(false), cycles_(0), resetDone_(false) {
    // Initialize EE registers to zero
    std::memset(regs_, 0, sizeof(regs_));
}

EE::~EE() = default;

const char* EE::getName() {
    return "Emotion Engine (EE)";
}

bool EE::executeInstruction(uint32_t opcode, uint32_t /*a*/, uint32_t /*b*/, uint32_t /*c*/) {
    // Foundation stub - actual instruction decoding will be added in later stages
    // For now, return false to indicate unhandled instruction
    return false;
}

uint32_t EE::readMemory(uint32_t address) {
    // Foundation stub - real memory read will handle PS2 memory map
    return 0;
}

void EE::writeMemory(uint32_t address, uint32_t value) {
    // Foundation stub - real memory write will handle PS2 memory map
    // Can update register values based on address ranges
    (void)address;
    (void)value;
}

void EE::stepTiming() {
    cycles_++;
}

uint64_t EE::getCycles() const {
    return cycles_;
}

void EE::reset() {
    std::memset(regs_, 0, sizeof(regs_));
    cycles_ = 0;
    interruptEnabled_ = false;
    resetDone_ = true;
}

void EE::resetRegisters() {
    std::memset(regs_, 0, sizeof(regs_));
}

void EE::setInterruptEnable(bool enable) {
    interruptEnabled_ = enable;
}

bool EE::isInterruptEnabled() const {
    return interruptEnabled_;
}

} // namespace retrops2