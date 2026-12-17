// Host-side Stage 2 validation helper.
// Usage: retrops2_bios_diagnostics_cli <path-to-your-own-PS2-BIOS>
// This tool never bundles or redistributes a BIOS; the path is supplied by the user.
#include "core/system/emulator.h"
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: retrops2_bios_diagnostics_cli <path-to-your-own-PS2-BIOS>\n";
        std::cerr << "Stage 2 manual validation: run with a BIOS you legally own.\n";
        return 2;
    }

    retrops2::system::Emulator emu;
    if (!emu.init()) {
        std::cerr << "init failed\n";
        return 1;
    }
    if (!emu.loadBios(argv[1])) {
        std::cerr << "BIOS load failed: " << emu.status().lastError << "\n";
        return 1;
    }

    std::cout << "=== RetroPS2 Stage 2 BIOS diagnostic report ===\n";
    std::cout << "bios=" << argv[1] << "\n";
    std::cout << emu.runBiosDiagnosticAndReport(50000, 16, 4096);
    std::cout << "state=" << static_cast<int>(emu.status().state)
              << " lastError=" << emu.status().lastError << "\n";

    if (emu.status().state == retrops2::system::EmulatorState::Error) {
        std::cerr << "Stage 2 validation: FAIL (emulator entered Error state)\n";
        return 1;
    }
    std::cout << "Stage 2 validation: run completed without Error state. "
              << "Review steps/reason/mmio_top above before claiming compatibility.\n";
    return 0;
}
