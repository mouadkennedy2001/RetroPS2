#ifndef RETROPS2_CORE_VU_VU_H
#define RETROPS2_CORE_VU_VU_H

#include <cstdint>
#include <vector>

namespace retrops2 {

// VU0 and VU1 (Vector Units) - Specialized vector processors
// Used for graphics, physics, and transform calculations in PS2

class VU {
public:
    VU();
    ~VU();

    // Load a microprogram to the VU
    bool loadMicroprogram(const uint8_t* program, size_t size);

    // Execute one VU instruction
    bool executeInstruction(uint32_t instruction);

    // Get VU status
    uint32_t getStatus() const;
    uint32_t getProgramCounter() const;

    // Vector operations helper methods
    // (graphics ops, matrix calculations, etc.)

    // Reset the VU core
    void reset();

private:
    uint8_t microcode_[4096];  // 4KB of VU RAM for microcode
    uint32_t programCounter_;
    uint32_t status_;
    bool used_;
};

} // namespace retrops2

#endif // RETROPS2_CORE_VU_VU_H
