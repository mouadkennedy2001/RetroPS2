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

void Memory::logMmio(uint32_t address, uint32_t value, uint8_t size, bool write, bool known) const {
    if (!mmioLogging_) return;
    if (mmioLog_.size() >= mmioLogMax_) { mmioLogDropped_++; return; }
    MmioAccess a;
    a.address = address;
    a.value = value;
    a.pc = debugPc_;
    a.size = size;
    a.write = write;
    a.known = known;
    mmioLog_.push_back(a);
}

bool Memory::isKnownMmio(uint32_t phys) const {
    // Conservative ranges for common EE-visible MMIO. Unknown addresses still return 0 but are logged as unknown.
    if (phys >= 0x10000000u && phys <= 0x1000FFFFu) return true; // EE timers/DMAC/INTC/SIF/GIF/VIF/FIFO regs
    if (phys >= 0x11000000u && phys <= 0x1100FFFFu) return true; // VU0/VU1/GS-ish area
    if (phys >= 0x12000000u && phys <= 0x12001FFFu) return true; // GS privileged regs
    if (phys >= 0x1F801000u && phys <= 0x1F9FFFFFu) return true; // IOP/peripheral mirrors seen by EE in some maps
    return false;
}

bool Memory::mmioStubRead(uint32_t phys, uint32_t& value, uint8_t size) const {
    if (!isKnownMmio(phys)) return false;
    // Default stub: return last written 32-bit value for the aligned register, else 0.
    const uint32_t aligned = phys & ~3u;
    auto it = mmioStubRegs_.find(aligned);
    const uint32_t reg = (it == mmioStubRegs_.end()) ? 0u : it->second;
    if (size == 1) {
        const uint32_t shift = (phys & 3u) * 8u;
        value = (reg >> shift) & 0xFFu;
    } else if (size == 2) {
        const uint32_t shift = (phys & 2u) * 8u;
        value = (reg >> shift) & 0xFFFFu;
    } else {
        value = reg;
    }
    return true;
}

bool Memory::mmioStubWrite(uint32_t phys, uint32_t value, uint8_t size) {
    if (!isKnownMmio(phys)) return false;
    const uint32_t aligned = phys & ~3u;
    uint32_t reg = 0;
    auto it = mmioStubRegs_.find(aligned);
    if (it != mmioStubRegs_.end()) reg = it->second;
    if (size == 1) {
        const uint32_t shift = (phys & 3u) * 8u;
        const uint32_t mask = 0xFFu << shift;
        reg = (reg & ~mask) | ((value & 0xFFu) << shift);
    } else if (size == 2) {
        const uint32_t shift = (phys & 2u) * 8u;
        const uint32_t mask = 0xFFFFu << shift;
        reg = (reg & ~mask) | ((value & 0xFFFFu) << shift);
    } else {
        reg = value;
    }
    mmioStubRegs_[aligned] = reg;
    return true;
}

uint8_t Memory::read8(uint32_t address) const {
    uint32_t off=0, sz=0; const uint8_t* p = mapRead(address, off, sz);
    if (p && off < sz) return p[off];
    const uint32_t phys = normalize(address);
    uint32_t v = 0;
    if (mmioStubRead(phys, v, 1)) { logMmio(phys, v, 1, false, true); return static_cast<uint8_t>(v & 0xFFu); }
    logMmio(phys, 0, 1, false, false);
    return 0;
}
uint16_t Memory::read16(uint32_t address) const {
    uint32_t off=0, sz=0; const uint8_t* p = mapRead(address, off, sz);
    if (p && off + 1 < sz) return readLE16(p + off);
    const uint32_t phys = normalize(address);
    uint32_t v = 0;
    if (mmioStubRead(phys, v, 2)) { logMmio(phys, v, 2, false, true); return static_cast<uint16_t>(v & 0xFFFFu); }
    logMmio(phys, 0, 2, false, false);
    return 0;
}
uint32_t Memory::read32(uint32_t address) const {
    uint32_t off=0, sz=0; const uint8_t* p = mapRead(address, off, sz);
    if (p && off + 3 < sz) return readLE32(p + off);
    const uint32_t phys = normalize(address);
    uint32_t v = 0;
    if (mmioHandler_ && mmioHandler_->mmioRead(phys, v)) { logMmio(phys, v, 4, false, true); return v; }
    if (mmioStubRead(phys, v, 4)) { logMmio(phys, v, 4, false, true); return v; }
    logMmio(phys, 0, 4, false, false);
    return 0;
}
uint64_t Memory::read64(uint32_t address) const {
    uint64_t lo = read32(address);
    uint64_t hi = read32(address + 4);
    return lo | (hi << 32);
}

void Memory::write8(uint32_t address, uint8_t value) {
    uint32_t off=0, sz=0; uint8_t* p = mapWrite(address, off, sz);
    if (p && off < sz) { p[off] = value; return; }
    const uint32_t phys = normalize(address);
    if (mmioStubWrite(phys, value, 1)) { logMmio(phys, value, 1, true, true); return; }
    logMmio(phys, value, 1, true, false);
}
void Memory::write16(uint32_t address, uint16_t value) {
    uint32_t off=0, sz=0; uint8_t* p = mapWrite(address, off, sz);
    if (p && off + 1 < sz) { writeLE16(p + off, value); return; }
    const uint32_t phys = normalize(address);
    if (mmioStubWrite(phys, value, 2)) { logMmio(phys, value, 2, true, true); return; }
    logMmio(phys, value, 2, true, false);
}
void Memory::write32(uint32_t address, uint32_t value) {
    uint32_t off=0, sz=0; uint8_t* p = mapWrite(address, off, sz);
    if (p && off + 3 < sz) { writeLE32(p + off, value); return; }
    const uint32_t phys = normalize(address);
    if (mmioHandler_ && mmioHandler_->mmioWrite(phys, value)) { logMmio(phys, value, 4, true, true); return; }
    if (mmioStubWrite(phys, value, 4)) { logMmio(phys, value, 4, true, true); return; }
    logMmio(phys, value, 4, true, false);
}
void Memory::write64(uint32_t address, uint64_t value) {
    write32(address, static_cast<uint32_t>(value & 0xFFFFFFFFu));
    write32(address + 4, static_cast<uint32_t>((value >> 32) & 0xFFFFFFFFu));
}

} // namespace retrops2::memory