#!/usr/bin/env python3
"""Generate a tiny MIPS32 ELF for RetroPS2 diagnostics (no proprietary code).

Usage: python3 scripts/make_diagnostic_elf.py output.elf

The program sets v0=42, then polls INTC_STAT (0x1000F000) in a loop so a
diagnostic report contains a run summary, CPU state and MMIO top-access data.
"""
import struct
import sys

ENTRY = 0x00100000
PHDR_OFF = 0x34
CODE_OFF = 0x80

# ADDIU v0,zero,42 ; LUI r1,0x1000 ; ORI r1,r1,0xF000 ;
# LW r3,0(r1) ; BEQ r0,r0,-2 (-> LW) ; NOP (delay slot)
CODE = [
    0x2402002A,
    0x3C011000,
    0x3421F000,
    0x8C230000,
    0x1000FFFE,
    0x00000000,
]


def build() -> bytes:
    image = bytearray(0x100)
    image[0:6] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", image, 16,
                     2,    # e_type = ET_EXEC
                     8,    # e_machine = EM_MIPS
                     1,    # e_version
                     ENTRY,
                     PHDR_OFF,
                     0,    # e_shoff
                     0,    # e_flags
                     52,   # e_ehsize
                     32,   # e_phentsize
                     1,    # e_phnum
                     0, 0, 0)
    struct.pack_into("<IIIIIIII", image, PHDR_OFF,
                     1,          # PT_LOAD
                     CODE_OFF,
                     ENTRY,
                     ENTRY,
                     4 * len(CODE),
                     4 * len(CODE),
                     5,          # PF_R | PF_X
                     0x1000)
    for i, word in enumerate(CODE):
        struct.pack_into("<I", image, CODE_OFF + 4 * i, word)
    return bytes(image)


def main() -> int:
    if len(sys.argv) != 2:
        print("Usage: python3 scripts/make_diagnostic_elf.py output.elf", file=sys.stderr)
        return 2
    with open(sys.argv[1], "wb") as f:
        f.write(build())
    print(f"wrote {sys.argv[1]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
