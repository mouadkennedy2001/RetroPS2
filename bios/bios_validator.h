#ifndef RETROPS2_BIOS_VALIDATOR_H
#define RETROPS2_BIOS_VALIDATOR_H

#include <cstddef>
#include <cstdint>
#include <string>

namespace retrops2::bios {

struct BiosCheckResult {
    bool valid = false;
    std::string region = "Unknown";
    std::string version = "Unknown";
    std::string error;
};

BiosCheckResult validateBiosBuffer(const uint8_t* data, size_t size);
BiosCheckResult validateBiosFile(const std::string& path);

} // namespace retrops2::bios

#endif