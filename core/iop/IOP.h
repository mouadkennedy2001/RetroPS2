#ifndef RETROPS2_CORE_IOP_IOP_H
#define RETROPS2_CORE_IOP_IOP_H

#include <array>
#include <cstdint>

namespace retrops2 {

class IOP {
public:
    IOP();
    ~IOP();

    // Input/output operations
    bool readInput(uint32_t deviceId, uint8_t& value);
    void writeOutput(uint32_t deviceId, const char* data);

    // Scan input devices
    void scanDevices();

    // Get current input state
    int getCurrentInputState() const;

private:
    uint32_t deviceIds_[16];
    std::array<uint8_t, 256> inputValues_;
};

} // namespace retrops2

#endif // RETROPS2_CORE_IOP_IOP_H
