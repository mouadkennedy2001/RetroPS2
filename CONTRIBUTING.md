# Contributing to RetroPS2

Thanks for your interest.

## Project status (important)
RetroPS2 is in early development. The project currently provides a foundation (UI, BIOS/ISO import + validation, JNI bridge, memory/EE skeleton, loaders) plus **boot diagnostics** (run summary, MMIO top-access summary, CPU state tracing from reset vector 0xBFC00000, `nativeGetBootDiagnosticReport`). It does not yet run commercial PS2 games.

## New API endpoint (added this milestone)
- `NativeBridge.nativeGetBootDiagnosticReport(maxMmioItems)` → returns `Emulator::bootDiagnosticReport()` text (run steps/exceptions + mmio log top-access).

## Rules
- Do not add copyrighted PS2 BIOS files or commercial game files.
- Do not copy code from emulators/projects with incompatible licenses.
- Prefer small, testable milestones over large unverified dumps.
- Keep ARMv7 (armeabi-v7a) compatibility in mind.
- Be honest in docs/status: no fake "playable" claims.

## Development priorities
1. Correctness (EE/IOP/memory/timers/interrupts)
2. Bootstrapping (BIOS/ELF paths, diagnostics)
3. Software renderer bring-up
4. GLES2 backend
5. Audio/input/save states
6. JIT only after interpreter correctness

## Build
See `README.md` and `DEVELOPMENT_STATUS.md`.