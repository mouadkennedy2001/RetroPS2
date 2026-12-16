#include "core/system/emulator.h"
#include "bios/bios_validator.h"
#include "loader/iso_loader.h"
#include <fstream>
#include <vector>

namespace retrops2::system {

Emulator::Emulator() = default;
Emulator::~Emulator() { shutdown(); }

bool Emulator::init() {
    status_ = EmulatorStatus{};
    memory_.reset();
    status_.state = EmulatorState::Ready;
    return true;
}

void Emulator::shutdown() {
    status_.state = EmulatorState::Uninitialized;
    status_.biosPath.clear();
    status_.gamePath.clear();
    status_.fps = 0.0f;
    status_.speedPercent = 0.0f;
}

bool Emulator::loadBios(const std::string& path) {
    auto r = retrops2::bios::validateBiosFile(path);
    if (!r.valid) {
        status_.state = EmulatorState::Error;
        status_.lastError = "BIOS invalid: " + r.error;
        return false;
    }
    // Load bytes into memory map (BIOS ROM region) for future boot work.
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) { status_.state = EmulatorState::Error; status_.lastError = "Cannot open BIOS file."; return false; }
    std::streamsize sz = f.tellg();
    f.seekg(0, std::ios::beg);
    std::vector<uint8_t> buf((size_t)sz);
    if (!f.read(reinterpret_cast<char*>(buf.data()), sz)) { status_.state = EmulatorState::Error; status_.lastError = "Cannot read BIOS file."; return false; }
    std::string memErr;
    if (!memory_.loadBios(buf.data(), buf.size(), memErr)) {
        status_.state = EmulatorState::Error;
        status_.lastError = "BIOS memory load failed: " + memErr;
        return false;
    }
    status_.biosPath = path;
    status_.state = EmulatorState::BiosLoaded;
    status_.lastError.clear();
    return true;
}

bool Emulator::loadBiosFromFile(const std::string& path) { return loadBios(path); }

bool Emulator::loadGame(const std::string& isoPath) {
    if (status_.biosPath.empty()) {
        status_.state = EmulatorState::Error;
        status_.lastError = "No BIOS configured.";
        return false;
    }
    auto iso = retrops2::loader::inspectIso(isoPath);
    if (!iso.valid) {
        status_.state = EmulatorState::Error;
        status_.lastError = "ISO invalid: " + iso.error;
        return false;
    }
    status_.gamePath = isoPath;
    status_.state = EmulatorState::GameLoaded;
    // Honest: parsing succeeds, but emulation core cannot boot yet.
    status_.lastError = "ISO parsed (serial=" + iso.serial + "). Emulation core not implemented yet; boot unavailable.";
    return false;
}

bool Emulator::start() {
    status_.lastError = "Cannot start: EE/IOP/GS/SPU2 execution core not implemented.";
    status_.state = (status_.gamePath.empty() ? EmulatorState::Ready : EmulatorState::GameLoaded);
    return false;
}

void Emulator::pause() { if (status_.state == EmulatorState::Running) status_.state = EmulatorState::Paused; }
void Emulator::resume() { /* no-op until running is possible */ }
void Emulator::reset() { status_.state = status_.biosPath.empty() ? EmulatorState::Ready : EmulatorState::BiosLoaded; status_.gamePath.clear(); }
void Emulator::stop() { status_.state = status_.biosPath.empty() ? EmulatorState::Ready : EmulatorState::BiosLoaded; status_.gamePath.clear(); status_.fps = 0; status_.speedPercent = 0; }

EmulatorStatus Emulator::status() const { return status_; }

} // namespace retrops2::system