// Host-side Stage 3 helper: run a user-supplied ELF through the diagnostic path.
// Usage: retrops2_elf_diagnostics_cli <path-to-elf> [maxSteps]
// Generate a sample with: python3 scripts/make_diagnostic_elf.py sample.elf
#include "core/system/emulator.h"
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: retrops2_elf_diagnostics_cli <path-to-elf> [maxSteps]\n";
        std::cerr << "Sample: python3 scripts/make_diagnostic_elf.py sample.elf\n";
        return 2;
    }
    int maxSteps = 50000;
    if (argc == 3) {
        maxSteps = std::atoi(argv[2]);
        if (maxSteps <= 0) {
            std::cerr << "maxSteps must be a positive integer\n";
            return 2;
        }
    }

    retrops2::system::Emulator emu;
    if (!emu.init()) {
        std::cerr << "init failed\n";
        return 1;
    }
    std::cout << "=== RetroPS2 Stage 3 ELF diagnostic report ===\n";
    std::cout << "elf=" << argv[1] << " maxSteps=" << maxSteps << "\n";
    // loadElf() is performed inside the report wrapper.
    std::string report = emu.runElfDiagnosticAndReport(argv[1], maxSteps, 16, 4096);
    std::cout << report;
    if (report.rfind("ELF load failed", 0) == 0) {
        std::cerr << "ELF diagnostic: FAIL (load error)\n";
        return 1;
    }
    std::cout << "v0=0x" << std::hex << emu.eeReg(2) << std::dec << "\n";
    std::cout << "state=" << static_cast<int>(emu.status().state)
              << " lastError=" << emu.status().lastError << "\n";

    if (emu.status().state == retrops2::system::EmulatorState::Error) {
        std::cerr << "ELF diagnostic: FAIL (emulator entered Error state)\n";
        return 1;
    }
    std::cout << "ELF diagnostic: run completed without Error state.\n";
    return 0;
}
