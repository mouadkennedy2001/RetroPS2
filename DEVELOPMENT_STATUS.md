# RetroPS2 — Development Status

**Date:** 2026-12-17  
**Milestone:** Stage 2 (in progress) — Core foundation + boot diagnostics path (plus Stage 1 foundation)

## ملخص (Summary)
هذا المرحلة تُرسّخ أساسًا حقيقيًا وقابل للبناء لمشروع RetroPS2 (محاكي PS2 مستقل). لا يُشغل ألعاب PS2 التجارية بعد. النوى الأساسية حقيقية (واجهة Android، تدفق استيراد/تحقق BIOS/ISO، جسر JNI، خريطة الذاكرة، مفسر EE الأولي، loaders). يتم بناء المشروع تدريجياً نحو توافق حقيقي مع ألعاب PS2 بعد اكتمال النواة.

## مراحل المشروع (Project Phases)
For this project, completing the current application means reliable BIOS/library/diagnostics/settings flows, truthful capability states, and a tested Android interface. It does not mean full PS2 game compatibility; that remains a separate core roadmap.

| Stage | Focus | Status |
|-------|-------|--------|
| **0** | Skeleton & UI shell + JNI bridge + CI + Pages | ✅ مكتملة |
| **1** | Foundation: project structure, Android UI, JNI, BIOS/ISO import flows | ✅ مكتملة |
| **2** | Core foundation: memory map, EE interpreter, ELF loader, COP0 exceptions, **boot diagnostics path**, INTC timers/interrupts, MMIO logging, host tests | 🔄 جارية |
| **3** | Execution loop + scheduler + timers/interrupt controller (ELF homebrew diagnostic run) | ⏳ معلقة |
| **4** | Graphics: software renderer + Android surface; GLES2 backend | ⏳ معلقة |
| **5** | System completeness: DMA/VIF/GIF/GS/SPU2/IOP, memory cards/save states | ⏳ معلقة |
| **6** | Performance: ARMv7/NEON optimizations + JIT (only after interpreter correctness) | ⏳ معلقة |

### Stage 0 — Skeleton & UI Shell (مكتملة)
- [x] واجهة تطبيق Android (Home / Games / BIOS / Settings / Controllers / Compatibility / About).
- [x] جسر JNI مع روابط native حقيقية.
- [x] سير عمل CI (Android CI + Android Demo Capture).
- [x] موقع GitHub Pages (docs/index.html).

### Stage 1 — Foundation: Project Structure, Android UI, JNI, BIOS/ISO Import Flows (مكتملة)
- [x] هيكل المشروع: `core/graphics/audio/input/bios/loader/storage/save/jit/tests/docs/android`.
- [x] واجهة Android مع التنقل بين Home، Games، BIOS، Settings، Controllers، Compatibility، About.
- [x] إدارة BIOS Manager: استيراد عبر Android Storage Access Framework (`ACTION_OPEN_DOCUMENT`), نسخ BIOS إلى `files/bios/`, التحقق من الحجم/non-zero/heuristics، استدعاء JNI validator، عرض filename/region/version/status، اختيار نشط/إعادة المسح/إزالة (تُحذف فقط نسخة التطبيق)، الاحتفاظ في SharedPreferences.
- [x] مكتبة الألعاب: استيراد ISO عبر SAF، نسخ ISO إلى `files/games/`، المسح الأساسي (serial SLUS_203.12 etc.)، إظهار title/serial/region/size/last played، إعادة المسح (rescan) وتحديث metadata، الاحتفاظ بالlibrary كـ JSON.
- [x] جسر JNI حقيقي للعمليات الأساسية.

### Stage 2 — Core Foundation (جارية - In Progress)
- [x] خريطة الذاكرة (Memory Map): RAM/Scratchpad/BIOS region, KSEG0/KSEG1 mirrors, R/W 8/16/32/64.
- [x] مفسر EE عينة MIPS (LUI/ORI/ADDIU/LW/SW/BEQ/BNE/ADDU/AND/SLL/J/JR/NOP) مع حالت delay slot.
- [x] محمل ELF32 (PT_LOAD segments, BSS zeroing, entry point).
- [x] استثناءات COP0 (MFC0/MTC0/ERET/DI/EI stubs) + EPC/Cause recorded on SYSCALL/BREAK.
- [x] نموذج INTC + مؤقتات EE + تسليم مقاطعة (interrupt delivery) مع اختبارات المضيف.
- [x] مسار تشخيص الإقلاع (Boot Diagnostics Path): تحميل BIOS النشط، تشغيل subset EE من متجه إعادة التهيئة (0xBFC00000)، تتبع حالة CPU، تسجيل top-access MMIO، vector BEV 0xBFC00180/0x80000180.
- [x] endpoint JNI `nativeGetBootDiagnosticReport(maxMmioItems)` → `Emulator::bootDiagnosticReport()`.
- [ ] التحقق من مسار تشخيص BIOS على صورة BIOS حقيقية (مقدمة من المستخدم) وجهاز Android.

### Stage 3 — Execution Loop + Scheduler (معلقة - Pending)
- [ ] حلقة التشغيل الكاملة (EE execution loop) + المجدول + متحكم المقاطعات (INTC status/mask/pending/acknowledge, 3 timer channels count/compare/mode, target flag, INTC line raise) + تسليم مقاطعة EE (Cause.IP & Status.IM IE=1 EXL=0 ERL=0 → ExcCode 0 vector 0x80000180),wired into `stepEE`/`runEEUntilError` with host tests incl. ELF timer-interrupt flow.
- [ ] دورة حياة السcheduler الكاملة (prescalers, accurate timer modes, MMIO register access, other interrupt sources).
- [ ] تشغيل تجريبي لـ ELF (homebrew diagnostic run, not commercial games).
- [ ] مخزن سجلات التتبع (trace ring buffer) للتشخيص.

### Stage 4 — Graphics (معلقة - Pending)
- [ ] عرض إطار الذاكرة البرمجي (software framebuffer renderer) + سطح Android.
- [ ] خلفية GLES2 (capability-checked).
- [ ] تعيين الإدخال (Input mapping) + لوحة PS2 (on-screen pad).
- [ ] backend صوتي (Oboe/OpenSL) + مزامنة (sync).

### Stage 5 — System Completeness (معلقة - Pending)
- [ ] DMA/VIF/GIF/GS/SPU2/IOP foundations.
- [ ] Memory cards/save states.
- [ ] قاعدة قاعدة توافق (Compatibility database) من اختبارات حقيقية فقط.

### Stage 6 — Performance (معلقة - Pending)
- [ ] تحسينات ARMv7/NEON.
- [ ] JIT (ARMv7) — فقط بعد صحة المفسر (interpreter correctness).

## ما يعمل الآن (What Works Right Now)
- واجهة تطبيق Android (Home / Games / BIOS / Settings / Controllers / Compatibility / About).
- BIOS Manager: استيراد BIOS عبر SAF، التحقق، اختيار نشط/إعادة المسح/إزالة، الاحتفاظ في SharedPreferences.
- Game Library: استيراد ISO عبر SAF، المسح الأساسي، إظهار title/serial/region/size/last played، إعادة المسح، الاحتفاظ بالlibrary كـ JSON.
- جسر JNI حقيقي للعمليات الأساسية.
- خريطة الذاكرة: RAM/Scratchpad/BIOS region, KSEG mirrors, R/W 8/16/32/64.
- مفسر EE عينة MIPS مع حالت delay slots، COP0 exception entry/ERET.
- محمل ELF32 (PT_LOAD, BSS zeroing, entry point) وخط أنابيب تشخيصية.
- تشخيصات Android لقراءة/خطوة/عرض آخر خطأ.
- إعدادات مستمرة (renderer/resolution/aspect/frame limit/vsync/audio sync).
- اختبارات المضيف (CTest) لـ validators/memory/EE/ELF.

## ما ليس قد تم بعد (What Is NOT Implemented - Major)
- تشغيل ألعاب PS2 التجارية (Booting/running commercial PS2 games) — غير مُنفذ بعد.
- EE كامل (R5900) instruction set / COP0/MMU/VU integration.
- IOP, DMA, VIF, GIF, GS, SPU2, timers/interrupts/scheduler full emulation.
- رسم بياني حقيقي (software renderer backend, GLES2/GLES3) — stubs only.
- صوت المخرج (Audio output/sync) — Oboe/OpenSL.
- تعيين الإدخال (controller mapping to PS2 pad, save states, memory cards) — UI placeholder.
- JIT (ARMv7) — not implemented (must come after interpreter correctness).
- جمع قاعدة توافق (compatibility database) من اختبارات حقيقية فقط.
- التحليل الكامل لـ ISO9660/SYSTEM.CNF parsing (current parser is basic serial scan).
- استكشاف قدرات OpenGL في وقت التشغيل.
- تخزين البطاقات الذاكرة (memory cards/save states) — not implemented.

## Build Results (this environment)
- Android Gradle wrapper: verified as Gradle 8.7. Build config conflict fixed; local APK build could not continue because no Android SDK installed. CI installs SDK, NDK, CMake.
- Host C++ tests: compiled directly with local g++ (MSYS2 UCRT64, C++17, `-Wall -Wextra -Wpedantic`) and executed: 143 checks passed, 0 failures (includes COP0 exception/ERET tests and INTC/timer interrupt flow tests). `core/system/emulator.cpp` compiles cleanly with no warnings. CMake/CTest still not installed locally; CI runs them.

## How to Build
- Host tests: `cmake -S . -B build_host -DBUILD_TESTING=ON && cmake --build build_host -j && ctest --test-dir build_host --output-on-failure`
- Android APK: `cd android && ./gradlew :app:assembleDebug` (Windows: `.\gradlew.bat :app:assembleDebug`)
- CI builds APK automatically on push (see `.github/workflows/android.yml`).

## Known Limitations / Risks
- Native library name/ABI must match device; CI builds `armeabi-v7a`, `arm64-v8a`, and `x86_64` for emulator UI capture.
- BIOS validation heuristic (size + non-zero + marker scan); doesn't fully verify copyrighted BIOS integrity or exact version.
- ISO import copies files into app storage (uses space). SAF direct streaming planned.
- Emulation cannot boot games yet; expected and reported honestly.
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
- [x] Proper MIPS delay-slot execution (branch/jump delay slot executed; branch-not-taken also executes delay slot; branch-in-delay-slot unsupported/explicit error).
- [x] JNI/Diagnostics CPU state exposure (PC/regs/last error) for BIOS/ELF stepping.
- [x] Trace ring buffer + JNI/Diagnostics trace view.
- [x] Minimal COP0 register file (MFC0/MTC0/ERET/DI/EI stubs) + EPC/Cause recorded on SYSCALL/BREAK.
- [x] COP0 exception entry/return increment: SYSCALL/BREAK/Reserved Instruction enter exception vector (BEV selects 0xBFC00180 or 0x80000180), EPC/Cause.BD/Status.EXL/EIE updated, ERET restores IE from EIE and returns to EPC (or ErrorEPC when ERL set).
- [ ] Full COP0/MMU/exception model (TLB/cache/privilege/accurate exception vectors, interrupt delivery).
- [x] BIOS boot execution diagnostics path: Emulator/NativeBridge expose loading active BIOS and stepping EE subset from reset vector with trace and CPU state (Diagnostics button).
- [x] Simplified interrupt controller + EE timer model (`core/scheduler/interrupt_controller.*`): INTC status/mask/pending/acknowledge, 3 timer channels, EE interrupt delivery (Cause.IP & Status.IM IE=1 EXL=0 ERL=0 → ExcCode 0 vector 0x80000180), wired into `Emulator::stepEE`/`runEEUntilError`, with host tests incl. an ELF timer-interrupt flow.
- [x] Boot diagnostics JNI endpoint: `nativeGetBootDiagnosticReport(maxMmioItems)` provides run summary + MMIO top-access summary for BIOS boot-path analysis.
- [x] Trace ring buffer + JNI/Diagnostics trace view (useful for BIOS boot failure diagnosis).
- [x] Minimal COP0 register file + EPC/Cause recorded on SYSCALL/BREAK.
- [x] COP0 exception entry/return increment.

### Milestone 3 (next - boot/loop)
- [~] EE execution loop + scheduler + timers/interrupt controller: simplified INTC + 3 EE timer channels + EE interrupt delivery + wired stepping loop are in place; full scheduler, prescalers/accurate timer modes, MMIO register access, other interrupt sources pending.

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
Completing a full PS2 emulator is a long multi-stage effort. This repo progresses in real, testable increments; it does **not** claim commercial game compatibility yet.
