#ifndef RETROPS2_MEMORY_H
#define RETROPS2_MEMORY_H

#include <cstdint>
#include <cstddef>
#include <vector>
#include <array>
#include <string>
#include <unordered_map>

namespace retrops2::memory {

struct MmioAccess {
    uint32_t address = 0;
    uint32_t value = 0;
    uint32_t pc = 0;
    uint8_t size = 0;     // 1,2,4,8
    bool write = false;
    bool known = false;   // true if handled by a stub/device model (future use)
};

class IMmioHandler {
public:
    virtual ~IMmioHandler() = default;
    // Return true if the address is handled. For reads, set value.
    virtual bool mmioRead(uint32_t phys, uint32_t& value) = 0;
    virtual bool mmioWrite(uint32_t phys, uint32_t value) = 0;
};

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

    // MMIO/unmapped access logging (diagnostic). Helps BIOS boot-path bring-up.
    void setMmioLogging(bool enabled) { mmioLogging_ = enabled; }
    bool mmioLogging() const { return mmioLogging_; }
    void setDebugPc(uint32_t pc) { debugPc_ = pc; }
    void clearMmioLog() { mmioLog_.clear(); mmioLogDropped_ = 0; }
    const std::vector<MmioAccess>& mmioLog() const { return mmioLog_; }
    size_t mmioLogDropped() const { return mmioLogDropped_; }

    void setMmioHandler(IMmioHandler* handler) { mmioHandler_ = handler; }

private:
    void logMmio(uint32_t address, uint32_t value, uint8_t size, bool write, bool known) const;
    bool isKnownMmio(uint32_t phys) const;
    bool mmioStubRead(uint32_t phys, uint32_t& value, uint8_t size) const;
    bool mmioStubWrite(uint32_t phys, uint32_t value, uint8_t size);

    std::vector<uint8_t> ram_;
    std::array<uint8_t, SCRATCHPAD_SIZE> scratch_{};
    std::vector<uint8_t> bios_;

    mutable bool mmioLogging_ = false;
    mutable uint32_t debugPc_ = 0;
    size_t mmioLogMax_ = 1024;
    mutable size_t mmioLogDropped_ = 0;
    mutable std::vector<MmioAccess> mmioLog_;
    std::unordered_map<uint32_t, uint32_t> mmioStubRegs_;
    IMmioHandler* mmioHandler_ = nullptr;

    static uint32_t normalize(uint32_t address);
    const uint8_t* mapRead(uint32_t address, uint32_t& offset, uint32_t& size) const;
    uint8_t* mapWrite(uint32_t address, uint32_t& offset, uint32_t& size);
};

} // namespace retrops2::memory

#endif