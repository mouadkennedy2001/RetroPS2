#ifndef RETROPS2_ELF_LOADER_H
#define RETROPS2_ELF_LOADER_H

#include <cstdint>
#include <string>
#include <vector>

namespace retrops2::memory { class Memory; }

namespace retrops2::loader {

struct ElfLoadResult {
    bool success = false;
    uint32_t entryPoint = 0;
    std::string error;
    std::vector<uint32_t> loadedSegments; // physical/virtual addresses loaded (for debug)
};

// Minimal ELF32 loader for PS2/EE homebrew (MIPS).
// Loads PT_LOAD segments into Memory. Not a full ELF implementation.
ElfLoadResult loadElf32IntoMemory(const std::string& path, retrops2::memory::Memory& mem);
ElfLoadResult loadElf32IntoMemory(const uint8_t* data, size_t size, retrops2::memory::Memory& mem);

} // namespace retrops2::loader

#endif