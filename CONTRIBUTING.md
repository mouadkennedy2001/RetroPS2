# Contributing to RetroPS2 / المساهمة في RetroPS2

Thanks for your interest! / شكراً لاهتمامك!

## Project status (important) / حالة المشروع (مهم)
**EN:** RetroPS2 is in early development. It currently provides a real foundation (Android UI, BIOS/ISO import + validation, JNI bridge, memory/EE skeleton, loaders) plus **boot diagnostics** (run summary, MMIO top-access summary, CPU state tracing from reset vector `0xBFC00000`, `nativeGetBootDiagnosticReport`). It **does not run commercial PS2 games yet**.

**AR:** RetroPS2 في تطوير مبكر. يوفر حالياً أساساً حقيقياً (واجهة Android، استيراد/تحقق BIOS/ISO، جسر JNI، خريطة الذاكرة/مفسر EE، loaders) بالإضافة إلى **تشخيصات الإقلاع** (ملخص التشغيل، ملخص أعلى وصول MMIO، تتبع CPU من متجه reset `0xBFC00000`، و `nativeGetBootDiagnosticReport`). **لا يشغل ألعاب PS2 التجارية بعد**.

**Diagnostic alpha:** [v0.1.0-alpha.4](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.4) is published as an unsigned debug APK for diagnostics only / نُشر إصدار Alpha تشخيصي `v0.1.0-alpha.4` كـAPK debug غير موقع للتشخيص فقط.

## Project Phases / مراحل المشروع

| Stage / المرحلة | Focus / التركيز | Status / الحالة |
|---|---|---|
| **0** | Skeleton & UI shell + JNI + CI + Pages | ✅ Done / مكتملة |
| **1** | Foundation: project structure, Android UI, JNI, BIOS/ISO import | ✅ Done / مكتملة |
| **2** | Core foundation: memory map, EE interpreter, ELF, COP0, boot diagnostics, INTC, MMIO | 🔄 Code-complete (pending real BIOS/device validation) / مكتملة برمجياً (بانتظار تحقق BIOS/جهاز حقيقي) |
| **3** | Execution loop + scheduler + timers/interrupts (ELF homebrew diagnostic run) | 🔄 In progress (diagnostics: wrappers/breakpoints/stop-on-exception/cycle-budget/trace & export, ELF sample, MMIO filtering/names, timer prescalers, INTC raise, VBlank clock & EE IRQ routing) / جارية (تشخيصات: أغلفة/نقاط توقف/إيقاف عند الاستثناء/ميزانية دورات/تتبع وتصدير، عيّنة ELF، تصفية وتسمية MMIO، مقياسات المؤقتات، رفع INTC، ساعة VBlank تشخيصية وتوجيه مقاطعاتها إلى EE) |
| **4** | Graphics: software renderer + Android surface; GLES2 backend | ⏳ Planned / مخطط |
| **5** | System: DMA/VIF/GIF/GS/SPU2/IOP, memory cards/save states | ⏳ Planned / مخطط |
| **6** | Performance: ARMv7/NEON + JIT (after interpreter correctness) | ⏳ Planned / مخطط |

## Key APIs / واجهات مهمة (Stage 2-3)
- `NativeBridge.nativeGetBootDiagnosticReport(maxMmioItems)` → `Emulator::bootDiagnosticReport()` (run summary + MMIO top-access summary).
- `Emulator::runBiosDiagnosticAndReport()` / `runDiagnosticAndReport()` / `runElfDiagnosticAndReport()` → one-call diagnostic reports (core/JNI/Android).
- Breakpoints: `addBreakpoint/removeBreakpoint/clearBreakpoint/breakpointsText()` (multiple breakpoints supported).
- Trace controls: `clearTrace()`, `traceText(maxItems, eventsOnly)`, `traceExportText(maxItems=0, eventsOnly)`, `traceEntryCount()`, `traceDroppedCount()`, `setTraceMax()/traceMax()` (`nativeGetTraceEvents`, `nativeExportTrace` on JNI/Android).
- VBlank diagnostics: `setVBlankEnabled()`, `setVBlankFrameCycles()`, `setVBlankEndDelayCycles()`, `vBlankStatusText()` (`nativeSetVBlankEnabled`, `nativeSetVBlankFrameCycles`, `nativeGetVBlankStatus` on JNI/Android).
- Scheduler/EE IRQ diagnostics: `eeInterruptPendingMask()`, `schedulerStatusText()` (`nativeGetSchedulerStatus` on JNI/Android) — simplified diagnostic INTC→Cause.IP mapping, see [docs/VBLANK_DIAGNOSTICS.md](docs/VBLANK_DIAGNOSTICS.md).
- MMIO diagnostics: `mmioStatisticsText()`, `mmioLogText(maxItems, knownOnly)` (expanded named register coverage).
- INTC/timers: `intcRaise()/intcAcknowledge()/intcSetMask()/intcStatusText()`, `intcLineName()`, `eeTimerMode()`, `eeTimerStatusText()` (`nativeRaiseIntcLine`, `nativeAcknowledgeIntcLine`, `nativeSetIntcMask`, `nativeGetIntcStatus`, `nativeGetTimerStatus` on JNI/Android), EE timer prescalers (CLKS), MODE COF/CMPE flags, single-shot compare IRQ, MMIO timer→INTC→EE interrupt path.

Use the MD docs as the source of truth for behavior and scope:
- [docs/ROADMAP.md](docs/ROADMAP.md) — roadmap / خارطة الطريق
- [DEVELOPMENT_STATUS.md](DEVELOPMENT_STATUS.md) — detailed status / الحالة التفصيلية
- [docs/STAGE2_VALIDATION.md](docs/STAGE2_VALIDATION.md) — Stage 2 manual validation protocol / بروتوكول تحقق المرحلة 2
- [docs/ELF_DIAGNOSTICS.md](docs/ELF_DIAGNOSTICS.md) — reproducible ELF diagnostic sample / عيّنة ELF تشخيصية
- [docs/MMIO_DIAGNOSTICS.md](docs/MMIO_DIAGNOSTICS.md) — MMIO known/unknown diagnostics / تشخيص MMIO
- [docs/TRACE_DIAGNOSTICS.md](docs/TRACE_DIAGNOSTICS.md) — trace buffer, event filter & export / التتبع وتصفية الأحداث والتصدير
- [docs/VBLANK_DIAGNOSTICS.md](docs/VBLANK_DIAGNOSTICS.md) — diagnostic VBlank clock, INTC lines & EE IRQ routing / ساعة VBlank التشخيصية وخطوط INTC وتوجيه المقاطعات إلى EE

## Rules / القواعد
- **No copyrighted BIOS or commercial game files.** / لا تضف BIOS أو ألعاب تجارية محفوظة الحقوق.
- **No code copied from incompatible-license projects.** / لا تنسخ كوداً من مشاريع ذات تراخيص غير متوافقة.
- **Small, testable milestones.** / milestones صغيرة وقابلة للاختبار.
- **Keep ARMv7 (armeabi-v7a) compatibility in mind.** / حافظ على توافق ARMv7.
- **Be honest in docs/status (no fake "playable" claims).** / كن صادقاً في التوثيق (لا ادعاءات تشغيل زائفة).

## Development priorities / أولويات التطوير
1. Correctness (EE/IOP/memory/timers/interrupts)
2. Bootstrapping (BIOS/ELF paths, diagnostics)
3. Software renderer bring-up
4. GLES2 backend
5. Audio/input/save states
6. JIT only after interpreter correctness

## Build / البناء
Android builds pin **NDK r30 (`30.0.16248370`)** + CMake 3.22.1 (see `android/app/build.gradle` and `.github/workflows/android.yml`). For a local NDK outside the SDK, set `sdk.dir`/`ndk.dir` in the gitignored `android/local.properties` (escape Windows backslashes). See `README.md` and `DEVELOPMENT_STATUS.md`.

## Good first contributions / مساهمات مناسبة للبداية
- Host tests for EE/Memory/loader edge cases
- Android UI polish (accessibility, RTL, small screens)
- Documentation improvements (Arabic/English)
- CI/build reliability fixes (with logs)

## Suggested repo topics / وسوم مقترحة
`playstation2` `ps2` `emulator` `android` `android-ndk` `kotlin` `cpp` `cmake` `jni` `emulation` `retro-gaming` `mips` `r5900`