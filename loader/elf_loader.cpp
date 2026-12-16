#include "loader/elf_loader.h"
#include "core/memory/memory.h"
#include <fstream>
#include <cstring>

namespace retrops2::loader {

namespace {
struct Elf32Ehdr {
    unsigned char e_ident[16];
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint32_t e_entry;
    uint32_t e_phoff;
    uint32_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
};
struct Elf32Phdr {
    uint32_t p_type;
    uint32_t p_offset;
    uint32_t p_vaddr;
    uint32_t p_paddr;
    uint32_t p_filesz;
    uint32_t p_memsz;
    uint32_t p_flags;
    uint32_t p_align;
};

static inline uint16_t rd16(const uint8_t* p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static inline uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }

static bool parseEhdr(const uint8_t* data, size_t size, Elf32Ehdr& eh, std::string& err) {
    if (size < sizeof(Elf32Ehdr)) { err = "ELF too small."; return false; }
    std::memcpy(eh.e_ident, data, 16);
    if (!(eh.e_ident[0] == 0x7F && eh.e_ident[1] == 'E' && eh.e_ident[2] == 'L' && eh.e_ident[3] == 'F')) {
        err = "Not an ELF file."; return false;
    }
    if (eh.e_ident[4] != 1) { err = "Only ELF32 supported."; return false; } // class
    if (eh.e_ident[5] != 1) { err = "Only little-endian ELF supported."; return false; }
    eh.e_type = rd16(data + 16);
    eh.e_machine = rd16(data + 18);
    eh.e_version = rd32(data + 20);
    eh.e_entry = rd32(data + 24);
    eh.e_phoff = rd32(data + 28);
    eh.e_shoff = rd32(data + 32);
    eh.e_flags = rd32(data + 36);
    eh.e_ehsize = rd16(data + 40);
    eh.e_phentsize = rd16(data + 42);
    eh.e_phnum = rd16(data + 44);
    eh.e_shentsize = rd16(data + 46);
    eh.e_shnum = rd16(data + 48);
    eh.e_shstrndx = rd16(data + 50);
    // MIPS (8) expected for PS2 EE homebrew, but don't hard-fail; report in debug paths if needed.
    if (eh.e_machine != 8) { err = "ELF machine is not MIPS (expected for PS2 EE)."; return false; }
    if (eh.e_phoff == 0 || eh.e_phnum == 0) { err = "ELF has no program headers."; return false; }
    return true;
}
} // namespace

ElfLoadResult loadElf32IntoMemory(const std::string& path, retrops2::memory::Memory& mem) {
    ElfLoadResult r;
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) { r.error = "Cannot open ELF file."; return r; }
    std::streamsize sz = f.tellg();
    if (sz <= 0) { r.error = "Empty ELF file."; return r; }
    f.seekg(0, std::ios::beg);
    std::vector<uint8_t> buf((size_t)sz);
    if (!f.read(reinterpret_cast<char*>(buf.data()), sz)) { r.error = "Failed to read ELF file."; return r; }
    return loadElf32IntoMemory(buf.data(), buf.size(), mem);
}

ElfLoadResult loadElf32IntoMemory(const uint8_t* data, size_t size, retrops2::memory::Memory& mem) {
    ElfLoadResult r;
    Elf32Ehdr eh{};
    std::string err;
    if (!parseEhdr(data, size, eh, err)) { r.error = err; return r; }

    const size_t phentsize = eh.e_phentsize ? eh.e_phentsize : sizeof(Elf32Phdr);
    for (uint16_t i = 0; i < eh.e_phnum; ++i) {
        size_t off = (size_t)eh.e_phoff + (size_t)i * phentsize;
        if (off + sizeof(Elf32Phdr) > size) { r.error = "Program header out of range."; return r; }
        Elf32Phdr ph{};
        ph.p_type = rd32(data + off + 0);
        ph.p_offset = rd32(data + off + 4);
        ph.p_vaddr = rd32(data + off + 8);
        ph.p_paddr = rd32(data + off + 12);
        ph.p_filesz = rd32(data + off + 16);
        ph.p_memsz = rd32(data + off + 20);
        ph.p_flags = rd32(data + off + 24);
        ph.p_align = rd32(data + off + 28);

        const uint32_t PT_LOAD = 1;
        if (ph.p_type != PT_LOAD) continue;
        if (ph.p_filesz > ph.p_memsz) { r.error = "Invalid PT_LOAD sizes."; return r; }
        if ((size_t)ph.p_offset + (size_t)ph.p_filesz > size) { r.error = "Segment data out of range."; return r; }

        // Load file bytes
        for (uint32_t b = 0; b < ph.p_filesz; ++b) {
            mem.write8(ph.p_vaddr + b, data[ph.p_offset + b]);
        }
        // Zero BSS tail
        for (uint32_t b = ph.p_filesz; b < ph.p_memsz; ++b) {
            mem.write8(ph.p_vaddr + b, 0);
        }
        r.loadedSegments.push_back(ph.p_vaddr);
    }

    if (r.loadedSegments.empty()) { r.error = "No PT_LOAD segments found."; return r; }
    r.entryPoint = eh.e_entry;
    r.success = true;
    return r;
}

} // namespace retrops2::loader