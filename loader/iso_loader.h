#ifndef RETROPS2_ISO_LOADER_H
#define RETROPS2_ISO_LOADER_H

#include <cstdint>
#include <string>

namespace retrops2::loader {

struct IsoInfo {
    std::string title;
    std::string serial;
    std::string region = "Unknown";
    uint64_t sizeBytes = 0;
    bool valid = false;
    std::string error;
};

IsoInfo inspectIso(const std::string& path);
std::string regionFromSerial(const std::string& serial);

} // namespace retrops2::loader

#endif