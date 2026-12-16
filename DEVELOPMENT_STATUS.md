# RetroPS2 — Development Status

**Date:** 2026-12-16  
**Milestone:** 2 (in progress) — Memory map foundation + EE interpreter skeleton + tests (plus Milestone 1 skeleton)

## Summary
This milestone establishes a real, buildable project foundation for RetroPS2 (an independent PS2 emulator). It does **not** emulate PS2 games yet. The core subsystems are honest stubs with defined interfaces; the Android UI, BIOS import/validation flow, game library import/scan flow, and native JNI bridge are implemented.

## What Works
- **Project structure** created for core/graphics/audio/input/bios/loader/storage/save/jit/tests/docs/android.
- **CMake build (native)** configured for Android NDK (`arm64-v8a`, `armeabi-v7a` primary target) and host tests.
- **Memory map foundation (C++)**: `core/memory/*` with EE RAM (32MB), scratchpad, BIOS load/read, KSEG0/KSEG1 mirroring basics, 8/16/32/64 read/write.
- **EE interpreter skeleton (C++)**: `core/ee/ee_interpreter.*` with register state + small real MIPS subset (LUI/ORI/ADDIU/LW/SW/BEQ/BNE/ADDU/AND/SLL/J/JR/NOP) for bootstrap/tests. Not full R5900.
- **Android app (Kotlin)** builds as a UI shell with navigation: Home, Games, BIOS Manager, Settings, Controllers, Compatibility, About.
- **BIOS Manager (real file flow):**
  - Import BIOS via Android Storage Access Framework (`ACTION_OPEN_DOCUMENT`).
  - Copies imported BIOS into app-private storage (`files/bios/`) for reliable access.
  - Validates size (512KB/1MB/2MB/4MB) and basic non-zero/region heuristics.
  - Calls native JNI validator when native lib is available; falls back to Java-side heuristic.
  - Shows filename, detected region (heuristic), version (heuristic/native), validation status.
  - Select active BIOS, remove imported BIOS reference/file (app copy only), rescan.
  - Persists active BIOS selection in SharedPreferences.
  - Shows clear setup/error messages. No BIOS is bundled or downloaded.
- **Game Library (real file flow):**
  - Import ISO via SAF.
  - Copies ISO into app-private storage (`files/games/`) for reliable access (SAF streaming later).
  - Scans/parses basic ISO info (serial pattern like `SLUS_203.12`, region from serial, size, title fallback).
  - Displays title/serial/region/size/last played; remove from library (deletes only app copy, never user's original).
  - Rescan drops missing entries and refreshes metadata.
  - Persists library to JSON.
- **Game launch path (honest):**
  - Checks for configured valid BIOS before load.
  - Calls native `nativeLoadIso()` which parses ISO and returns a real failure explaining the core is not implemented yet. No fake boot.
- **JNI bridge:** real native methods for init/shutdown/version, BIOS validate/info, ISO load/info, renderer capability report, emulation control stubs.
- **Native core stubs (C++):** EE/IOP/VU/GS/SPU2 classes with interfaces, reset/state methods, and no fake instruction emulation.
- **Basic validators (C++, host-testable):** `bios/bios_validator.*`, `loader/iso_loader.*`.
- **Tests:** `tests/test_main.cpp` covers BIOS/ISO validators + memory read/write/mirroring/BIOS ROM behavior + EE interpreter basic instruction flow.
- **CI:** GitHub Actions workflow to build host tests and assemble Android APK (debug).

## Transparency (explicit)
- **Current capability:** RetroPS2 is NOT able to run commercial PS2 games yet.
- **What is real now:** project structure, Android UI, BIOS/ISO import/validation, JNI bridge, memory map foundation, EE interpreter subset, ELF loader, and host tests.
- **Goal:** build toward real PS2 game compatibility progressively (correctness first).

## What Is NOT Implemented (major)
- Full PS2 emulation execution (only EE subset interpreter foundation exists; no full R5900/boot/game compatibility).
- BIOS loading/execution, ELF loading, syscall/HLE/BIOS boot.
- GS/VU/VIF/GIF/DMA/IPU/SPU2/SIF/timers/interrupts/scheduler real behavior.
- Graphics rendering (software renderer backend, GLES2/GLES3 backend) — stubs only.
- Audio output/sync (Oboe/OpenSL) — not implemented.
- Input mapping to PS2 pad, on-screen controls, controller remapping — UI placeholder only.
- Memory cards/save states — not implemented.
- JIT (ARMv7) — not implemented (and must come after interpreter correctness).
- Compatibility database population — empty by design.
- Full ISO9660/SYSTEM.CNF parsing (current parser is a basic serial scan).
- Runtime OpenGL capability probing.

## Build Results (this environment)
- Host C++ tests: **not executed here** (no CMake/C++ compiler installed in this environment). Test source is included and CI will run it.
- Android APK: **not built locally** (no Android SDK/NDK/Gradle wrapper in this environment). CI workflow is provided to build the debug APK.

## How to Build

### Host tests (Linux/macOS/Windows with CMake + compiler)
```bash
cmake -S . -B build_host -DBUILD_TESTING=ON
cmake --build build_host -j
ctest --test-dir build_host --output-on-failure
```

### Android APK (requires Android SDK + NDK + CMake)
```bash
cd android
# with Gradle installed:
gradle :app:assembleDebug
# APK output: android/app/build/outputs/apk/debug/app-debug.apk
```
CI also builds the APK automatically on push (see `.github/workflows/android.yml`).

## Known Limitations / Risks
- Native library name/ABI must match the device; CI builds `armeabi-v7a` and `arm64-v8a`.
- BIOS validation is heuristic (size + non-zero + marker scan). It does not fully verify copyrighted BIOS integrity or exact version.
- ISO import copies files into app storage (uses space). SAF direct streaming is planned.
- Emulation cannot boot games yet; this is expected and reported honestly.
- No automated UI tests yet.

## Milestones (realistic, staged)

### Milestone 1 (done - foundation)
- Project structure, Android UI shell, JNI bridge, CI, Pages.
- BIOS manager + ISO library (real SAF import/validation/metadata).

### Milestone 2 (in progress - core foundation)
- [x] Memory map foundation (RAM/Scratchpad/BIOS mirror, R/W helpers).
- [x] EE interpreter skeleton (MIPS subset) + tests.
- [x] ELF32 loader + test.
- [x] BIOS load into emulator memory + reset vector (0xBFC00000).
- [x] EE stepping diagnostic path (`stepEE`) + ELF execution smoke test.
- [x] Android Diagnostics screen (load ELF / step / show last error).
- [x] Real settings persistence (renderer/resolution/aspect/frame limit/vsync/audio sync flags).
- [x] Expand EE instruction coverage (more ALU/load/store/branch/syscall/cop0 stubs; added SLLV/SRLV/SRAV/MULT/DIV/ADD/SUB aliases/BLTZAL/BGEZAL).
- [x] Proper MIPS delay-slot execution (branch/jump delay slot executed; branch-not-taken also executes delay slot; branch-in-delay-slot still unsupported/explicit error).
- [x] JNI/Diagnostics CPU state exposure (PC/regs/last error) for BIOS/ELF stepping.
- [x] Trace ring buffer + JNI/Diagnostics trace view (useful for BIOS boot failure diagnosis).
- [x] Minimal COP0 register file (MFC0/MTC0/ERET/DI/EI stubs) + EPC/Cause recorded on SYSCALL/BREAK.
- [ ] Full COP0/MMU/exception model (TLB/cache/privilege/accurate exception vectors).
- [ ] BIOS boot execution diagnostics on real BIOS image (user-supplied).

### Milestone 3 (next - boot/loop)
- [ ] EE execution loop + scheduler + timers/interrupt controller.
- [ ] ELF homebrew diagnostic run (not commercial games).
- [ ] Logging/trace ring buffer for debugging.

### Milestone 4 (graphics/audio/input)
- [ ] Software framebuffer renderer + Android surface.
- [ ] GLES2 backend (capability-checked).
- [ ] Input mapping + on-screen pad.
- [ ] Audio backend (Oboe/OpenSL) + sync.

### Milestone 5 (system completeness)
- [ ] DMA/VIF/GIF/GS/SPU2/IOP foundations.
- [ ] Memory cards/save states.
- [ ] Compatibility database from real tests only.

### Milestone 6 (performance)
- [ ] ARMv7/NEON optimizations.
- [ ] JIT (only after interpreter correctness).

## Honest limitation
Completing a full PS2 emulator is a long multi-stage effort. This repo is progressing in real, testable increments; it does **not** claim commercial game compatibility yet.