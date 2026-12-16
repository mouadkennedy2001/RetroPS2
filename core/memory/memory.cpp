#include "core/memory/memory.h"
#include <cstring>
#include <algorithm>

namespace retrops2::memory {

static inline uint32_t readLE32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static inline uint16_t readLE16(const uint8_t* p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static inline void writeLE16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static inline void writeLE32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

Memory::Memory() : ram_(EE_RAM_SIZE, 0) {}

void Memory::reset() {
    std::fill(ram_.begin(), ram_.end(), 0);
    scratch_.fill(0);
    // BIOS is kept loaded unless explicitly replaced.
}

uint32_t Memory::normalize(uint32_t address) {
    // Basic PS2 virtual segment masking (KUSEG/KSEG0/KSEG1).
    // This is a simplified foundation, not a full MMU/TLB implementation.
    if (address >= 0x80000000 && address <= 0x9FFFFFFF) return address - 0x80000000; // KSEG0
    if (address >= 0xA0000000 && address <= 0xBFFFFFFF) return address - 0xA0000000; // KSEG1
    return address; // KUSEG / physical-like
}

bool Memory::loadBios(const uint8_t* data, size_t size, std::string& error) {
    if (!data || size == 0) { error = "Empty BIOS data."; return false; }
    if (size > BIOS_MAX_SIZE) { error = "BIOS too large."; return false; }
    bios_.assign(data, data + size);
    return true;
}

const uint8_t* Memory::mapRead(uint32_t address, uint32_t& offset, uint32_t& size) const {
    uint32_t phys = normalize(address);
    // EE RAM: 0x00000000 - 0x01FFFFFF (mirrored in first 32MB)
    if (phys < EE_RAM_SIZE) { offset = phys; size = EE_RAM_SIZE; return ram_.data(); }
    // Scratchpad: 0x70000000 - 0x70003FFF
    if (phys >= 0x70000000 && phys < 0x70000000 + SCRATCHPAD_SIZE) {
        offset = phys - 0x70000000; size = SCRATCHPAD_SIZE; return scratch_.data();
    }
    // BIOS: 0x1FC00000 - 0x1FFFFFFF (mirrored by BIOS size)
    if (phys >= 0x1FC00000 && phys < 0x20000000) {
        if (bios_.empty()) return nullptr;
        uint32_t biosOff = (phys - 0x1FC00000) % static_cast<uint32_t>(bios_.size());
        offset = biosOff; size = static_cast<uint32_t>(bios_.size()); return bios_.data();
    }
    return nullptr;
}

uint8_t* Memory::mapWrite(uint32_t address, uint32_t& offset, uint32_t& size) {
    uint32_t phys = normalize(address);
    if (phys < EE_RAM_SIZE) { offset = phys; size = EE_RAM_SIZE; return ram_.data(); }
    if (phys >= 0x70000000 && phys < 0x70000000 + SCRATCHPAD_SIZE) {
        offset = phys - 0x70000000; size = SCRATCHPAD_SIZE; return scratch_.data();
    }
    // BIOS is ROM (ignore writes)
    return nullptr;
}

void Memory::logMmio(uint32_t address, uint32_t value, uint8_t size, bool write) const {
    if (!mmioLogging_) return;
    if (mmioLog_.size() >= mmioLogMax_) { mmioLogDropped_++; return; }
    MmioAccess a;
    a.address = address;
    a.value = value;
    a.pc = debugPc_;
    a.size = size;
    a.write = write;
    a.known = false;
    mmioLog_.push_back(a);
}

uint8_t Memory::read8(uint32_t address) const {
    uint32_t off=0, sz=0; const uint8_t* p = mapRead(address, off, sz);
    if (!p || off >= sz) { logMmio(address, 0, 1, false); return 0; }
    return p[off];
}
uint16_t Memory::read16(uint32_t address) const {
    uint32_t off=0, sz=0; const uint8_t* p = mapRead(address, off, sz);
    if (!p || off + 1 >= sz) { logMmio(address, 0, 2, false); return 0; }
    return readLE16(p + off);
}
uint32_t Memory::read32(uint32_t address) const {
    uint32_t off=0, sz=0; const uint8_t* p = mapRead(address, off, sz);
    if (!p || off + 3 >= sz) { logMmio(address, 0, 4, false); return 0; }
    return readLE32(p + off);
}
uint64_t Memory::read64(uint32_t address) const {
    uint64_t lo = read32(address);
    uint64_t hi = read32(address + 4);
    return lo | (hi << 32);
}

void Memory::write8(uint32_t address, uint8_t value) {
    uint32_t off=0, sz=0; uint8_t* p = mapWrite(address, off, sz);
    if (!p || off >= sz) { logMmio(address, value, 1, true); return; }
    p[off] = value;
}
void Memory::write16(uint32_t address, uint16_t value) {
    uint32_t off=0, sz=0; uint8_t* p = mapWrite(address, off, sz);
    if (!p || off + 1 >= sz) { logMmio(address, value, 2, true); return; }
    writeLE16(p + off, value);
}
void Memory::write32(uint32_t address, uint32_t value) {
    uint32_t off=0, sz=0; uint8_t* p = mapWrite(address, off, sz);
    if (!p || off + 3 >= sz) { logMmio(address, value, 4, true); return; }
    writeLE32(p + off, value);
}
void Memory::write64(uint32_t address, uint64_t value) {
    write32(address, static_cast<uint32_t>(value & 0xFFFFFFFFu));
    write32(address + 4, static_cast<uint32_t>((value >> 32) & 0xFFFFFFFFu));
}

} // namespace retrops2::memory