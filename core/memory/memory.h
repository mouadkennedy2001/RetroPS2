#ifndef RETROPS2_MEMORY_H
#define RETROPS2_MEMORY_H

#include <cstdint>
#include <cstddef>
#include <vector>
#include <array>
#include <string>

namespace retrops2::memory {

// Minimal PS2 memory map foundation (not complete).
// Focus: EE RAM/scratchpad/BIOS regions with basic mirroring for RAM.
class Memory {
public:
    static constexpr uint32_t EE_RAM_SIZE = 32 * 1024 * 1024;      // 32MB
    static constexpr uint32_t SCRATCHPAD_SIZE = 16 * 1024;         // 16KB
    static constexpr uint32_t BIOS_MAX_SIZE = 4 * 1024 * 1024;     // up to 4MB

    Memory();

    void reset();
    bool loadBios(const uint8_t* data, size_t size, std::string& error);

    uint8_t  read8(uint32_t address) const;
    uint16_t read16(uint32_t address) const;
    uint32_t read32(uint32_t address) const;
    uint64_t read64(uint32_t address) const;

    void write8(uint32_t address, uint8_t value);
    void write16(uint32_t address, uint16_t value);
    void write32(uint32_t address, uint32_t value);
    void write64(uint32_t address, uint64_t value);

    size_t biosSize() const { return bios_.size(); }

private:
    std::vector<uint8_t> ram_;
    std::array<uint8_t, SCRATCHPAD_SIZE> scratch_{};
    std::vector<uint8_t> bios_;

    static uint32_t normalize(uint32_t address);
    const uint8_t* mapRead(uint32_t address, uint32_t& offset, uint32_t& size) const;
    uint8_t* mapWrite(uint32_t address, uint32_t& offset, uint32_t& size);
};

} // namespace retrops2::memory

#endif