#include "bios/bios_validator.h"
#include <fstream>
#include <vector>
#include <algorithm>

namespace retrops2::bios {

static std::string detectRegion(const uint8_t* buf, size_t len) {
    std::string s(reinterpret_cast<const char*>(buf), std::min<size_t>(len, 256 * 1024));
    std::string lower = s;
    for (auto& c : lower) if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    if (lower.find("europe") != std::string::npos) return "Europe";
    if (lower.find("america") != std::string::npos || lower.find("usa") != std::string::npos) return "USA";
    if (lower.find("japan") != std::string::npos) return "Japan";
    return "Unknown";
}

static std::string detectVersion(const uint8_t* buf, size_t len) {
    std::string s(reinterpret_cast<const char*>(buf), std::min<size_t>(len, 256 * 1024));
    for (size_t i = 0; i + 8 < s.size(); ++i) {
        if ((s[i] == 'v' || s[i] == 'V') && s[i+1] == 'e' && s[i+2] == 'r') {
            std::string out;
            for (size_t j = i; j < s.size() && j < i + 24; ++j) {
                char c = s[j];
                if (c >= 32 && c < 127) out.push_back(c);
                else break;
            }
            if (out.size() > 3) return out;
        }
    }
    return "Unknown";
}

BiosCheckResult validateBiosBuffer(const uint8_t* data, size_t size) {
    BiosCheckResult r;
    const size_t k512 = 512 * 1024;
    const size_t k1m = 1024 * 1024;
    const size_t k2m = 2 * 1024 * 1024;
    const size_t k4m = 4 * 1024 * 1024;
    if (!(size == k512 || size == k1m || size == k2m || size == k4m)) {
        r.error = "Invalid BIOS size. Expected 512KB, 1MB, 2MB, or 4MB.";
        return r;
    }
    bool allZero = true;
    for (size_t i = 0; i < std::min<size_t>(size, 4096); i += 16) {
        if (data[i] != 0) { allZero = false; break; }
    }
    if (allZero) {
        r.error = "BIOS data appears empty/zeroed.";
        return r;
    }
    r.region = detectRegion(data, size);
    r.version = detectVersion(data, size);
    r.valid = true;
    return r;
}

BiosCheckResult validateBiosFile(const std::string& path) {
    BiosCheckResult r;
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) { r.error = "Cannot open file."; return r; }
    std::streamsize size = f.tellg();
    f.seekg(0, std::ios::beg);
    std::vector<uint8_t> buf((size_t)size);
    if (!f.read(reinterpret_cast<char*>(buf.data()), size)) {
        r.error = "Failed to read file.";
        return r;
    }
    return validateBiosBuffer(buf.data(), buf.size());
}

} // namespace retrops2::bios