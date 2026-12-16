#ifndef RETROPS2_CORE_EE_EE_H
#define RETROPS2_CORE_EE_EE_H

#include <cstdint>
#include <cstddef>

// EE (Emotion Engine) - main CPU of the PlayStation 2
// Implements the EE instruction set, microcode dispatch, and core timing

namespace retrops2 {

// Core state for the Emotion Engine
class EE {
public:
    EE();
    ~EE();

    // Core identification
    static const char* getName();

    // Instruction execution (called by the interpreter)
    bool executeInstruction(uint32_t opcode, uint32_t a, uint32_t b, uint32_t c);

    // Memory access functions
    uint32_t readMemory(uint32_t address);
    void writeMemory(uint32_t address, uint32_t value);

    // Timing state
    void stepTiming();
    uint64_t getCycles() const;
    void reset();

    // Reset core registers
    void resetRegisters();

    // Interrupt enable state
    void setInterruptEnable(bool enable);
    bool isInterruptEnabled() const;

private:
    // EE registers (simplified representation for initial foundation)
    uint32_t regs_[8];
    bool interruptEnabled_;
    uint64_t cycles_;
    bool resetDone_;
};

} // namespace retrops2

#endif // RETROPS2_CORE_EE_EE_H
