#include "loader/iso_loader.h"
#include <fstream>
#include <vector>
#include <algorithm>
#include <cctype>

namespace retrops2::loader {

std::string regionFromSerial(const std::string& serial) {
    if (serial.rfind("SCUS", 0) == 0 || serial.rfind("SLUS", 0) == 0) return "USA";
    if (serial.rfind("SCES", 0) == 0 || serial.rfind("SLES", 0) == 0) return "Europe";
    if (serial.rfind("SCPS", 0) == 0 || serial.rfind("SLPS", 0) == 0 || serial.rfind("SCPM", 0) == 0) return "Japan";
    return "Unknown";
}

static std::string basenameNoExt(const std::string& path) {
    auto slash = path.find_last_of("/\\");
    std::string name = (slash == std::string::npos) ? path : path.substr(slash + 1);
    auto dot = name.rfind('.');
    if (dot != std::string::npos) name = name.substr(0, dot);
    return name;
}

IsoInfo inspectIso(const std::string& path) {
    IsoInfo info;
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) { info.error = "Cannot open ISO file."; return info; }
    info.sizeBytes = static_cast<uint64_t>(f.tellg());
    f.seekg(0, std::ios::beg);

    // Basic size sanity: PS2 ISOs are typically > 1MB
    if (info.sizeBytes < 1024 * 1024) {
        info.error = "File too small to be a valid PS2 ISO image.";
        return info;
    }

    const size_t toRead = static_cast<size_t>(std::min<uint64_t>(info.sizeBytes, 2 * 1024 * 1024));
    std::vector<char> buf(toRead);
    if (!f.read(buf.data(), buf.size())) {
        info.error = "Failed to read ISO data.";
        return info;
    }

    // Scan for PS2 boot serial pattern: XXXX_000.00
    for (size_t i = 0; i + 11 <= buf.size(); ++i) {
        if (std::isupper((unsigned char)buf[i]) && std::isupper((unsigned char)buf[i+1]) &&
            std::isupper((unsigned char)buf[i+2]) && std::isupper((unsigned char)buf[i+3]) &&
            buf[i+4] == '_' && std::isdigit((unsigned char)buf[i+5]) && std::isdigit((unsigned char)buf[i+6]) &&
            std::isdigit((unsigned char)buf[i+7]) && buf[i+8] == '.' &&
            std::isdigit((unsigned char)buf[i+9]) && std::isdigit((unsigned char)buf[i+10])) {
            info.serial = std::string(buf.data() + i, 11);
            info.region = regionFromSerial(info.serial);
            break;
        }
    }

    info.title = basenameNoExt(path);
    info.valid = true; // structurally readable; full ISO9660 validation is a later milestone
    return info;
}

} // namespace retrops2::loader