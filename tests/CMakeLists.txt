cmake_minimum_required(VERSION 3.18)

# Simple test executable (no external gtest dependency required for this milestone)
add_executable(retrops2_basic_tests
    test_main.cpp
    ../bios/bios_validator.cpp
    ../loader/iso_loader.cpp
    ../loader/elf_loader.cpp
    ../core/memory/memory.cpp
    ../core/ee/ee_interpreter.cpp
    ../core/scheduler/interrupt_controller.cpp
    ../core/system/emulator.cpp
)

target_include_directories(retrops2_basic_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

add_test(NAME basic_tests COMMAND retrops2_basic_tests)