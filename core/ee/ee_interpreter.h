#ifndef RETROPS2_EE_INTERPRETER_H
#define RETROPS2_EE_INTERPRETER_H

#include <cstdint>
#include <array>
#include <string>
#include "core/memory/memory.h"

namespace retrops2::ee {

struct EERegisters {
    std::array<uint32_t, 32> gpr{}; // 32-bit view for base MIPS subset (simplified)
    uint32_t pc = 0;
    uint32_t hi = 0;
    uint32_t lo = 0;
    uint64_t cycles = 0;
    std::array<uint32_t, 32> cop0{}; // minimal COP0 (0=Index,12=Status,13=Cause,14=EPC,15=PRId,... simplified)
};

struct StepResult {
    bool ok = true;
    bool branched = false;
    std::string error;
};

// Minimal EE interpreter foundation (MIPS subset).
// NOT a full R5900 implementation. Executes a small set of instructions for tests/bootstrap.
class EEInterpreter {
public:
    explicit EEInterpreter(retrops2::memory::Memory& mem);

    void reset(uint32_t pc = 0);
    EERegisters& regs() { return regs_; }
    const EERegisters& regs() const { return regs_; }

    StepResult step(); // fetch/decode/execute one instruction

private:
    retrops2::memory::Memory& mem_;
    EERegisters regs_;

    void setReg(uint32_t idx, uint32_t value);
    uint32_t getReg(uint32_t idx) const;
};

} // namespace retrops2::ee

#endif