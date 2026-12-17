# RetroPS2 — Development Status

**Date:** 2026-12-17  
**Milestone:** 2 (in progress) — Memory map foundation + EE interpreter skeleton + tests + boot diagnostics path (plus Milestone 1 skeleton)

## Summary
This milestone establishes a real, buildable project foundation for RetroPS2 (an independent PS2 emulator). It does **not** emulate PS2 games yet. The core subsystems are honest stubs with defined interfaces; the Android UI, BIOS import/validation flow, game library import/scan flow, native JNI bridge, and boot diagnostics (run summary, MMIO top-access summary, trace, CPU state) are implemented.

## Application Delivery Stages
For this project, completing the current application means reliable BIOS/library/diagnostics/settings flows, truthful capability states, and a tested Android interface. It does not mean full PS2 game compatibility; that remains a separate core roadmap.

### Stage 1 — App correctness (in progress)
- [x] Reject zero-filled BIOS files when native validation is unavailable.
- [x] Keep imported filenames collision-safe and only delete app-owned files.
- [x] Show recent library entries and route home actions to working screens.
- [x] Show ISO details without presenting the unsupported boot path as playable.
- [x] Send renderer selection to the existing JNI setter and report backend limitations.
- [x] Move BIOS/ISO file copies and ISO metadata scanning off the UI thread.
- [x] Add focused import tests for unique names, deletion scope, and stream handling.
- [ ] Run BIOS import, library import/removal, settings persistence, and diagnostics smoke checks on Android.

### Stage 2 — PS2-inspired interface (in progress)
- [x] Establish a charcoal/blue palette and a functional home dashboard.
- [x] Make diagnostics and information pages scrollable and density-aware.
- [x] Apply shared palette and framed surfaces to BIOS/library lists and navigation.
- [ ] Apply the visual system consistently to BIOS, library, settings, and navigation states.
- [ ] Review layout and text at phone, tablet, portrait, and landscape sizes.

### Stage 3 — Real project media (pending Android capture)
- [ ] Run the Android Demo Capture workflow; it follows Home navigation on an x86_64 emulator and uploads a real-screen GIF artifact.
- [ ] Add the captured GIF and replace README mockups with real emulator screenshots; do not imply game boot works.
- [ ] Verify image and animation rendering in GitHub README and Pages.

### Stage 4 — Release checks (pending)
- [ ] Build debug APK and run host tests in CI.
- [ ] Complete an Android smoke test and record any remaining limitations.
- [ ] Update README, Pages, and release notes from the verified build.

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
- **Game-library action (honest):**
  - Shows the selected ISO's title, serial, region, and size without requiring a BIOS.
  - Game boot is not offered until the execution core is implemented; the native load method reports that limitation.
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
- Android Gradle wrapper: verified as Gradle 8.7. The build configuration conflict is fixed; a local APK build could not continue because no Android SDK is installed. CI installs the SDK, NDK, and CMake.
- Host C++ tests: compiled directly with the local g++ (MSYS2 UCRT64, C++17, `-Wall -Wextra -Wpedantic`) and executed: 143 checks passed, 0 failures (includes COP0 exception/ERET tests and INTC/timer interrupt flow tests). `core/system/emulator.cpp` compiles cleanly with no warnings. CMake/CTest themselves are still not installed locally; CI runs them.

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
./gradlew :app:assembleDebug
# APK output: android/app/build/outputs/apk/debug/app-debug.apk
```

On Windows PowerShell, run `.\gradlew.bat :app:assembleDebug` from the `android` directory.
CI also builds the APK automatically on push (see `.github/workflows/android.yml`).

## Known Limitations / Risks
- Native library name/ABI must match the device; CI builds `armeabi-v7a`, `arm64-v8a`, and `x86_64` for emulator UI capture.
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
- [x] COP0 exception entry/return increment: SYSCALL/BREAK/Reserved Instruction enter the exception vector (BEV selects 0xBFC00180 or 0x80000180), EPC/Cause.BD/Status.EXL/EIE updated, ERET restores IE from EIE and returns to EPC (or ErrorEPC when ERL is set). Host tests added.
- [ ] Full COP0/MMU/exception model (TLB/cache/privilege/accurate exception vectors, interrupt delivery).
- [x] BIOS boot execution diagnostics path: Emulator/NativeBridge expose loading the active BIOS and stepping the EE subset from the reset vector with trace and CPU state (Diagnostics button).
- [x] Simplified interrupt controller + EE timer model (`core/scheduler/interrupt_controller.*`): INTC status/mask/pending/acknowledge, 3 timer channels (count/compare/mode, target flag, INTC line raise), EE interrupt delivery (Cause.IP & Status.IM with IE=1, EXL=0, ERL=0 -> ExcCode 0 vector 0x80000180), wired into `Emulator::stepEE`/`runEEUntilError`, with host tests incl. an ELF timer-interrupt flow.
- [x] Boot diagnostics JNI endpoint: `nativeGetBootDiagnosticReport(maxMmioItems)` provides run summary + MMIO top-access summary for BIOS boot-path analysis.
- [ ] Validate the BIOS diagnostics path on a real BIOS image (user-supplied) and Android device.

### Milestone 3 (next - boot/loop)
- [~] EE execution loop + scheduler + timers/interrupt controller: simplified INTC + 3 EE timer channels + EE interrupt delivery + wired stepping loop are in place (`core/scheduler/interrupt_controller.*`); full scheduler, prescalers/accurate timer modes, MMIO register access, and other interrupt sources are still pending.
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