cmake_minimum_required(VERSION 3.18)
project(RetroPS2 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(ANDROID)
    message(STATUS "Building for Android: ${ANDROID_ABI}, API ${ANDROID_PLATFORM}")
    if(ANDROID_ABI STREQUAL "armeabi-v7a")
        add_compile_options(-march=armv7-a -mfpu=neon -mfloat-abi=softfp)
        add_compile_definitions(RETROPS2_ARM_NEON=1 RETROPS2_ARM32=1)
    elseif(ANDROID_ABI STREQUAL "arm64-v8a")
        add_compile_definitions(RETROPS2_ARM64=1)
    endif()
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    find_library(log-lib log)
    find_library(android-lib android)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -Wno-unused-parameter -Wno-missing-field-initializers)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -O0 -DDEBUG)
else()
    add_compile_options(-O2 -DNDEBUG)
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Core stub sources (real files, minimal implementations)
set(CORE_SOURCES
    core/ee/EE.cpp
    core/ee/ee_interpreter.cpp
    core/iop/IOP.cpp
    core/vu/VU.cpp
    core/gs/GS.cpp
    core/spu2/SPU2.cpp
    core/system/emulator.cpp
    core/memory/memory.cpp
    core/scheduler/interrupt_controller.cpp
    bios/bios_validator.cpp
    loader/iso_loader.cpp
    loader/elf_loader.cpp
)

# Main shared library loaded by Android via System.loadLibrary("retrops2_core")
if(ANDROID)
    list(APPEND CORE_SOURCES android/jni/retrops2_jni.cpp)
endif()
add_library(retrops2_core SHARED ${CORE_SOURCES})

target_include_directories(retrops2_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
)

if(ANDROID)
    target_link_libraries(retrops2_core ${log-lib} ${android-lib})
endif()

# Optional: build host-side tests when not cross-compiling for Android
if(BUILD_TESTING AND NOT ANDROID)
    enable_testing()
    add_subdirectory(tests)

    # Manual Stage 2 validation helper (BIOS path supplied by the user at runtime).
    add_executable(retrops2_bios_diagnostics_cli
        tools/bios_diagnostics_cli.cpp
        core/system/emulator.cpp
        core/memory/memory.cpp
        core/ee/ee_interpreter.cpp
        core/scheduler/interrupt_controller.cpp
        bios/bios_validator.cpp
        loader/iso_loader.cpp
        loader/elf_loader.cpp
    )
    target_include_directories(retrops2_bios_diagnostics_cli PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif()

message(STATUS "RetroPS2 configured. Core sources: ${CORE_SOURCES}")