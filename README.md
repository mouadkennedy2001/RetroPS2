# RetroPS2

RetroPS2 is an **independent PlayStation 2 emulator project built from scratch** (C++ core + Android/Kotlin frontend).  
This repository is in an early foundation stage: it contains a real project structure, Android UI shell, BIOS/game import flows, JNI bridge, and basic validators — **but it does not run PS2 games yet**.

> **Status:** Alpha skeleton. Emulation core subsystems (EE/IOP/GS/SPU2/etc.) are stubs. See [`DEVELOPMENT_STATUS.md`](DEVELOPMENT_STATUS.md).

## Goals
- Maximize compatibility and correctness (accuracy over hacks).
- Support older Android devices, including **ARMv7 (armeabi-v7a)** and Android TV.
- No Vulkan requirement. OpenGL ES 2.0 baseline; GLES3 optional; software renderer planned.
- Real BIOS/game loading flow (user-supplied files only).

## Legal / Safety
- **No PS2 BIOS is bundled, downloaded, or linked.** You must provide your own legally obtained BIOS.
- **No commercial game files are bundled or linked.**
- BIOS files are validated locally and stored in app-private storage only when imported.

## What’s in this milestone
- Android UI: Home, Games, BIOS Manager, Settings, Controllers, Compatibility, About.
- BIOS Manager: SAF import, size/heuristic validation, active BIOS selection, rescan/remove.
- Game Library: SAF ISO import, basic serial/region scan, list/remove/rescan, persistent library.
- JNI bridge to native core (real calls, honest errors).
- C++ stubs for EE/IOP/VU/GS/SPU2 + BIOS/ISO validators.
- Host unit tests for validators.
- GitHub Actions workflow for host tests + Android debug APK.

## Build

### Android (debug APK)
Prereqs: Android SDK, NDK, CMake, JDK 17.
```bash
cd android
gradle :app:assembleDebug
```
Output: `android/app/build/outputs/apk/debug/app-debug.apk`

### Host tests
```bash
cmake -S . -B build_host -DBUILD_TESTING=ON
cmake --build build_host -j
ctest --test-dir build_host --output-on-failure
```

## Project layout
See the repository tree (`core/`, `graphics/`, `audio/`, `input/`, `bios/`, `loader/`, `android/`, `tests/`, `docs/`).

## Contributing / Next steps
The next milestones focus on: memory map, EE interpreter foundation + tests, BIOS/ELF loading, scheduler/timers, and a real software renderer surface. JIT comes only after interpreter correctness.

## Disclaimer
PlayStation 2 is a trademark of Sony. RetroPS2 is not affiliated with or endorsed by Sony.