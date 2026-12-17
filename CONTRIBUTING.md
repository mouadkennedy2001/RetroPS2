# Contributing to RetroPS2

شكراً لاهتمامك.

## حالة المشروع (مهم)
RetroPS2 في تطوير مبكر. يوفّر المشروع حالياً أساساً (واجهة، استيراد/تحقق BIOS/ISO، جسر JNI، هيكل الذاكرة/EE، loaders) بالإضافة إلى **تشخيصات الإقلاع** (ملخص التشغيل، ملخص الوصول MMIO، تتبع حالة CPU من متجه إعادة التهيئة 0xBFC00000، `nativeGetBootDiagnosticReport`). لا يُشغل ألعاب PS2 التجارية بعد.

## مراحل المشروع (Project Phases)

| المرحلة | التركيز | الحالة |
|---------|---------|--------|
| **0** | Skeleton & UI shell + JNI + CI + Pages | ✅ مكتملة |
| **1** | Foundation: project structure, Android UI, JNI, BIOS/ISO import | ✅ مكتملة |
| **2** | Core foundation: memory map, EE interpreter, ELF, COP0, boot diagnostics, INTC, MMIO | 🔄 جارية |
| **3** | Execution loop + scheduler + timers/interrupts (ELF homebrew run) | ⏳ معلقة |
| **4** | Graphics: software renderer + Android surface; GLES2 backend | ⏳ معلقة |
| **5** | System: DMA/VIF/GIF/GS/SPU2/IOP, memory cards/save states | ⏳ معلقة |
| **6** | Performance: ARMv7/NEON + JIT (after interpreter correctness) | ⏳ معلقة |

## New API endpoint (added this milestone)
- `NativeBridge.nativeGetBootDiagnosticReport(maxMmioItems)` → returns `Emulator::bootDiagnosticReport()` text (run steps/exceptions + mmio log top-access).

## القواعد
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