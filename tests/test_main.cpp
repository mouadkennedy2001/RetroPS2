#include "bios/bios_validator.h"
#include "loader/iso_loader.h"
#include <iostream>
#include <vector>
#include <cstdio>
#include <fstream>
#include <cassert>

static int g_fail = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::cerr << "[FAIL] " << msg << "\n"; ++g_fail; } else { std::cout << "[OK] " << msg << "\n"; } } while(0)

static void test_bios_validator_rejects_bad_size() {
    std::vector<uint8_t> buf(1234, 0xAA);
    auto r = retrops2::bios::validateBiosBuffer(buf.data(), buf.size());
    CHECK(!r.valid, "BIOS rejects bad size");
    CHECK(!r.error.empty(), "BIOS bad size has error");
}

static void test_bios_validator_accepts_4mb_nonzero() {
    std::vector<uint8_t> buf(4 * 1024 * 1024, 0);
    // Put some non-zero bytes and a region marker
    const char* marker = "Sony Computer Entertainment America";
    for (size_t i = 0; marker[i]; ++i) buf[0x100 + i] = (uint8_t)marker[i];
    buf[0] = 0xAA;
    auto r = retrops2::bios::validateBiosBuffer(buf.data(), buf.size());
    CHECK(r.valid, "BIOS accepts 4MB non-zero buffer");
    CHECK(r.region == "USA", "BIOS detects USA region marker");
}

static void test_bios_validator_rejects_zeroed() {
    std::vector<uint8_t> buf(4 * 1024 * 1024, 0);
    auto r = retrops2::bios::validateBiosBuffer(buf.data(), buf.size());
    CHECK(!r.valid, "BIOS rejects zeroed buffer");
}

static void test_iso_region_from_serial() {
    CHECK(retrops2::loader::regionFromSerial("SLUS_203.12") == "USA", "serial SLUS -> USA");
    CHECK(retrops2::loader::regionFromSerial("SLES_503.58") == "Europe", "serial SLES -> Europe");
    CHECK(retrops2::loader::regionFromSerial("SLPS_250.00") == "Japan", "serial SLPS -> Japan");
    CHECK(retrops2::loader::regionFromSerial("XXXX_000.00") == "Unknown", "unknown serial");
}

static void test_iso_inspect_missing_file() {
    auto r = retrops2::loader::inspectIso("no_such_file.iso");
    CHECK(!r.valid, "ISO missing file invalid");
    CHECK(!r.error.empty(), "ISO missing file has error");
}

static void test_iso_inspect_small_file() {
    const char* path = "tmp_small.iso";
    {
        std::ofstream f(path, std::ios::binary);
        f << "tiny";
    }
    auto r = retrops2::loader::inspectIso(path);
    std::remove(path);
    CHECK(!r.valid, "ISO too-small file invalid");
}

static void test_iso_inspect_finds_serial() {
    const char* path = "tmp_test.iso";
    {
        std::vector<uint8_t> buf(2 * 1024 * 1024, 0);
        const char* serial = "BOOT2 = cdrom0:\\SLUS_203.12;1";
        for (size_t i = 0; serial[i]; ++i) buf[0x1000 + i] = (uint8_t)serial[i];
        std::ofstream f(path, std::ios::binary);
        f.write(reinterpret_cast<const char*>(buf.data()), buf.size());
    }
    auto r = retrops2::loader::inspectIso(path);
    std::remove(path);
    CHECK(r.valid, "ISO valid readable file");
    CHECK(r.serial == "SLUS_203.12", "ISO finds serial");
    CHECK(r.region == "USA", "ISO region from serial");
}

int main() {
    std::cout << "RetroPS2 basic tests\n";
    test_bios_validator_rejects_bad_size();
    test_bios_validator_accepts_4mb_nonzero();
    test_bios_validator_rejects_zeroed();
    test_iso_region_from_serial();
    test_iso_inspect_missing_file();
    test_iso_inspect_small_file();
    test_iso_inspect_finds_serial();
    std::cout << "Failures: " << g_fail << "\n";
    return g_fail == 0 ? 0 : 1;
}