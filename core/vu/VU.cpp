#include "core/vu/VU.h"
#include <cstring>

namespace retrops2 {

VU::VU() : programCounter_(0), status_(0), used_(false) {
    // Initialize VU microcode memory
    std::memset(microcode_, 0, sizeof(microcode_));
}

VU::~VU() = default;

bool VU::loadMicroprogram(const uint8_t* program, size_t size) {
    if (size > sizeof(microcode_)) {
        return false; // Too large
    }
    std::memcpy(microcode_, program, size);
    programCounter_ = 0;
    used_ = true;
    return true;
}

bool VU::executeInstruction(uint32_t instruction) {
    if (!used_) {
        return false; // No microprogram loaded
    }
    // Foundation stub - actual VU instruction execution will be implemented later
    (void)instruction;
    return true;
}

uint32_t VU::getStatus() const {
    return status_;
}

uint32_t VU::getProgramCounter() const {
    return programCounter_;
}

void VU::reset() {
    std::memset(microcode_, 0, sizeof(microcode_));
    programCounter_ = 0;
    status_ = 0;
    used_ = false;
}

} // namespace retrops2