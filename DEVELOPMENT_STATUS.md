# RetroPS2 — Development Status / حالة التطوير

**Date / التاريخ:** 2026-12-25  
**Current Stage / المرحلة الحالية:** Stage 2 code-complete (pending real BIOS/device validation) + Stage 3 in progress (diagnostics) / المرحلة 2 مكتملة برمجياً (بانتظار تحقق BIOS/جهاز حقيقي) + المرحلة 3 جارية (تشخيصات)  
**Diagnostic Alpha Release / إصدار Alpha تشخيصي:** [v0.1.0-alpha.4](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.4) — unsigned debug APK (`arm64-v8a`, `armeabi-v7a`, `x86_64`), pre-release for diagnostics only / بناء debug غير موقع للتشخيص فقط

## Progress / التقدم (Real / واقعي)
### A) First diagnostic alpha APK (`v0.1.0-alpha`)
- **Progress / التقدم:** 70% `███████░░░`
- **Done / منجز:** UI, BIOS/ISO flows, JNI/core foundation, boot diagnostics, Android diagnostics, Stage 3 diagnostic wrappers/breakpoints/stop-on-exception + trace controls (clear/drop/capacity/event filter/full export) + EE cycle budget + reproducible ELF diagnostic sample + MMIO known/unknown filtering & expanded register naming + EE timer prescalers/MODE flags/single-shot compare IRQ + manual INTC raise/status diagnostics + optional diagnostic VBlank clock & EE Cause.IP IRQ routing + MMIO timer→INTC→EE interrupt path & timer status + INTC line naming/acknowledge/mask controls
- **Remaining / المتبقي:** real BIOS/device validation, signed production release build (unsigned diagnostic alpha `v0.1.0-alpha.4` is published), and continued Stage 3 bring-up / التحقق على BIOS وجهاز حقيقي، بناء إنتاج موقع (نُشر Alpha تشخيصي غير موقع)، ومواصلة أعمال المرحلة 3

### B) Stable release (`v1.0-stable`, meaningful compatibility)
- **Progress / التقدم:** 4% `░░░░░░░░░░`
- **Reality / الواقع:** foundation/diagnostics only; full EE/IOP/GS/DMA/audio/input/save states/compatibility/perf still mostly unimplemented.
- **Scope note / ملاحظة:** 70% is for **diagnostic alpha APK**, not game compatibility. / 70% لإصدار تشخيصي فقط وليست لتوافق الألعاب.

## Summary / ملخص
**EN:** This milestone establishes a real, buildable foundation for RetroPS2 (independent PS2 emulator). It does **not** run commercial PS2 games yet. Real components today: Android UI, BIOS/ISO import+validation, JNI bridge, memory map, EE interpreter subset, ELF loader, COP0 exceptions, INTC/timer model, MMIO logging, and boot diagnostics (run summary, MMIO top-access summary, CPU state tracing).

**AR:** هذه المرحلة تؤسس قاعدة حقيقية قابلة للبناء لمشروع RetroPS2 (محاكي PS2 مستقل). المشروع **لا يشغل** ألعاب PS2 التجارية بعد. المكونات الحقيقية الحالية: واجهة Android، استيراد/تحقق BIOS/ISO، جسر JNI، خريطة الذاكرة، مجموعة فرعية من مفسر EE، محمل ELF، استثناءات COP0، نموذج INTC/Timers، تسجيل MMIO، وتشخيصات الإقلاع (ملخص التشغيل، أعلى وصول MMIO، تتبع حالة CPU).

## Project Phases / مراحل المشروع

| Stage | Focus | Status |
|---|---|---|
| **0** | Skeleton & UI shell + JNI bridge + CI + Pages | ✅ Done / مكتملة |
| **1** | Foundation: project structure, Android UI, JNI, BIOS/ISO import flows | ✅ Done / مكتملة |
| **2** | Core foundation: memory map, EE interpreter, ELF loader, COP0 exceptions, boot diagnostics path, INTC timers/interrupts, MMIO logging, host tests | 🔄 Code-complete (pending real BIOS/device validation) / مكتملة برمجياً (بانتظار تحقق BIOS/جهاز حقيقي) |
| **3** | Execution loop + scheduler + timers/interrupt controller (ELF homebrew diagnostic run) | 🔄 In progress (diagnostics: wrappers/breakpoints/stop-on-exception/cycle-budget/trace controls, event filter & full export, ELF sample, MMIO filtering & expanded names, timer prescalers/flags, INTC raise/status/line names/acknowledge/mask, diagnostic VBlank clock & EE IRQ routing, MMIO timer→INTC→EE path & timer status) / جارية (تشخيصات) |
| **4** | Graphics: software renderer + Android surface; GLES2 backend | ⏳ Planned / مخطط |
| **5** | System completeness: DMA/VIF/GIF/GS/SPU2/IOP, memory cards/save states | ⏳ Planned / مخطط |
| **6** | Performance: ARMv7/NEON optimizations + JIT (after interpreter correctness) | ⏳ Planned / مخطط |

## Stage checklists / قوائم المراحل

### Stage 0 — Skeleton & UI Shell (Done / مكتملة)
- [x] Android UI (Home / Games / BIOS / Settings / Controllers / Compatibility / About).
- [x] JNI bridge with real native calls.
- [x] CI workflows (Android CI + Android Demo Capture).
- [x] GitHub Pages (`docs/index.html`).

### Stage 1 — Foundation (Done / مكتملة)
- [x] Project structure (`core/graphics/audio/input/bios/loader/storage/save/jit/tests/docs/android`).
- [x] BIOS Manager: SAF import, copy to app storage, validation, active selection, rescan/remove, persistence.
- [x] Game Library: SAF ISO import, basic scan/metadata, rescan/remove, JSON persistence.
- [x] Honest "not bootable yet" behavior for game load.

### Stage 2 — Core Foundation (Code-complete, pending real BIOS/device validation / مكتملة برمجياً، بانتظار تحقق BIOS/جهاز حقيقي)
- [x] Memory map foundation (RAM/Scratchpad/BIOS mirror, R/W helpers).
- [x] EE interpreter skeleton (MIPS subset) + tests.
- [x] ELF32 loader + test.
- [x] BIOS load into emulator memory + reset vector (`0xBFC00000`).
- [x] EE stepping diagnostic path (`stepEE`) + ELF execution smoke test.
- [x] Android Diagnostics screen (load ELF / step / show last error / CPU state / trace).
- [x] Real settings persistence (renderer/resolution/aspect/frame limit/vsync/audio sync flags).
- [x] Expanded EE instruction coverage (more ALU/load/store/branch/syscall/cop0 stubs).
- [x] Proper MIPS delay-slot execution.
- [x] JNI/Diagnostics CPU state exposure.
- [x] Trace ring buffer + JNI/Diagnostics trace view.
- [x] Minimal COP0 register file (MFC0/MTC0/ERET/DI/EI stubs) + EPC/Cause recorded.
- [x] COP0 exception entry/return increment (SYSCALL/BREAK/RI vectors, BEV selection, Status.EXL/EIE, ERET).
- [x] BIOS boot execution diagnostics path (load active BIOS + step from reset vector with trace/CPU state).
- [x] Simplified INTC + EE timer model + EE interrupt delivery wired into stepping; host tests incl. ELF timer-interrupt flow.
- [x] Boot diagnostics JNI endpoint `nativeGetBootDiagnosticReport(maxMmioItems)` + wired in Android Diagnostics screen + host test.
- [x] Synthetic-BIOS end-to-end host test (`loadBios` from `0xBFC00000` → `runBiosDiagnosticAndReport`) + CI.
- [x] Manual validation helper `retrops2_bios_diagnostics_cli` + bilingual protocol in [docs/STAGE2_VALIDATION.md](docs/STAGE2_VALIDATION.md).
- [ ] Validate BIOS diagnostics path on a real BIOS image (user-supplied) + Android device. **Still pending: no real BIOS/device output has been supplied, so Stage 2 is not 100%.** / لم يصل نتيجة من BIOS حقيقي/جهاز، لذا المرحلة 2 ليست 100%.

### Stage 3 — Execution loop + scheduler (In progress / جارية)
- [x] One-call BIOS diagnostic convenience: `runBiosDiagnosticAndReport()` (native/JNI/Android diagnostics) for faster boot-path iteration.
- [x] Breakpoint support for EE diagnostic runs (`setBreakpoint/clearBreakpoint`) + JNI/NativeBridge + Android Diagnostics controls + host test.
- [x] Generic/ELF diagnostic report wrappers: `runDiagnosticAndReport()` / `runElfDiagnosticAndReport()` + JNI/NativeBridge + Android Diagnostics button + host test.
- [x] `runEEDiagnostic(..., stopOnException)` option for BIOS/ELF bring-up + host test.
- [x] Stop-on-exception param on report wrappers (`runDiagnosticAndReport` / `runBiosDiagnosticAndReport` / `runElfDiagnosticAndReport`) + JNI/NativeBridge + Android Diagnostics button + host test.
- [x] Long-run trace controls: `clearTrace()`, `traceEntryCount()`, `traceDroppedCount()`, `traceText()` + JNI/NativeBridge + Android "Clear trace" button + host test.
- [x] EE cycle budget: `runEEDiagnostic(..., maxCycles)` + `RunSummary::cyclesExecuted` + `runSummaryText()` + JNI/NativeBridge + Android Diagnostics button + host test.
- [x] Multiple EE breakpoints: `addBreakpoint/removeBreakpoint/clearBreakpoint/breakpointsText()` + JNI/NativeBridge + Android Diagnostics buttons + host test.
- [x] Reproducible ELF diagnostic sample: `scripts/make_diagnostic_elf.py` + `retrops2_elf_diagnostics_cli` + host test + bilingual [docs/ELF_DIAGNOSTICS.md](docs/ELF_DIAGNOSTICS.md).
- [x] MMIO diagnostics: `mmioStatisticsText()` + `mmioLogText(maxItems, knownOnly)` + JNI/NativeBridge + Android buttons + host test + bilingual [docs/MMIO_DIAGNOSTICS.md](docs/MMIO_DIAGNOSTICS.md).
- [x] EE timer prescalers (CLKS 1/1, 1/16, 1/256, 1/1024), MODE COF/CMPE status flags, and single-shot compare IRQ + host test.
- [x] Trace capacity control (`setTraceMax/traceMax`) + manual INTC raise/status diagnostics (`intcRaise/intcStatusText`) + JNI/NativeBridge + Android buttons + host test.
- [x] Trace event filter (`traceText(..., eventsOnly)` / `nativeGetTraceEvents`) + expanded MMIO register naming (GS/IPU/MCH/VIF/SIF/DMAC) + JNI/NativeBridge + Android button + host test.
- [x] Full trace export (`traceExportText(maxItems=0, eventsOnly)` / `nativeExportTrace`) + Android export buttons + host test + bilingual [docs/TRACE_DIAGNOSTICS.md](docs/TRACE_DIAGNOSTICS.md).
- [x] Optional cycle-driven VBlank diagnostic clock (`setVBlankEnabled` / `nativeGetVBlankStatus`) + Android buttons + host test + bilingual [docs/VBLANK_DIAGNOSTICS.md](docs/VBLANK_DIAGNOSTICS.md).
- [x] VBlank INTC → EE Cause.IP diagnostic routing (IP3/IP4) + `schedulerStatusText()` / `nativeGetSchedulerStatus` + Android button + host test.
- [x] MMIO timer → INTC → EE interrupt end-to-end diagnostic + `eeTimerStatusText()` / `nativeGetTimerStatus` + Android button + host test.
- [x] Full INTC line naming (`intcLineName`, `intc_lines=`) + `nativeAcknowledgeIntcLine()` / `nativeSetIntcMask()` + Android buttons + host test.
- [ ] Complete EE execution loop + scheduler integration.
- [ ] Accurate timer clock gating/prescaler edge cases, broader MMIO device behavior beyond named stubs/known-only filtering, video-accurate automatic interrupt sources and real PS2 INTC→EE routing (a simplified diagnostic VBlank clock/IRQ mapping is in place).
- [ ] Broader homebrew coverage beyond the tiny diagnostic sample (not commercial games).

### Stage 4 — Graphics/audio/input (Planned / مخطط)
- [ ] Software framebuffer renderer + Android surface.
- [ ] GLES2 backend (capability-checked).
- [ ] Input mapping + on-screen pad.
- [ ] Audio backend (Oboe/OpenSL) + sync.

### Stage 5 — System completeness (Planned / مخطط)
- [ ] DMA/VIF/GIF/GS/SPU2/IOP foundations.
- [ ] Memory cards/save states.
- [ ] Compatibility database from real tests only.

### Stage 6 — Performance (Planned / مخطط)
- [ ] ARMv7/NEON optimizations.
- [ ] JIT (only after interpreter correctness).

## What works / ما يعمل
**EN**
- Android UI + BIOS Manager + Game Library (real SAF import/validation/persistence flows).
- Native JNI bridge (real methods).
- Memory map + EE interpreter subset + delay slots + COP0 exceptions/ERET.
- ELF32 loader + diagnostic stepping.
- Boot diagnostics path (BIOS load at reset vector, trace/CPU state/MMIO top-access summary).
- Host tests (CTest) covering validators/memory/EE/ELF/INTC/timers/MMIO/boot report.
- Android debug APK builds with NDK r30 (`30.0.16248370`) for `arm64-v8a`, `armeabi-v7a`, `x86_64` (build/packaging verified; **not** device boot validation).

**AR**
- واجهة Android + مدير BIOS + مكتبة الألعاب (تدفقات SAF حقيقية للاستيراد/التحقق/الحفظ).
- جسر JNI حقيقي.
- خريطة الذاكرة + مجموعة فرعية من مفسر EE + delay slots + استثناءات COP0/ERET.
- محمل ELF32 + تنفيذ تشخيصي بالخطوات.
- مسار تشخيص الإقلاع (تحميل BIOS عند reset vector، trace/حالة CPU/ملخص MMIO).
- اختبارات المضيف (CTest) للمدققات/الذاكرة/EE/ELF/INTC/Timers/MMIO/تقرير الإقلاع.
- بناء APK تصحيح أندرويد بنجاح بـ NDK r30 (`30.0.16248370`) للمعماريات `arm64-v8a` و`armeabi-v7a` و`x86_64` (تحقق ترجمة/تغليف فقط، **وليس** تحقق إقلاع على جهاز).

## What is NOT implemented / ما لم يُنفذ بعد
**EN**
- Running commercial PS2 games (not implemented).
- Full EE/IOP/GS/VU/VIF/GIF/DMA/SPU2/timers/interrupts/scheduler behavior.
- Real rendering backends and emulation loop.
- Audio output/sync, controller mapping, save states, memory cards.
- JIT.

**AR**
- تشغيل ألعاب PS2 التجارية (غير منفذ).
- اكتمال سلوك EE/IOP/GS/VU/VIF/GIF/DMA/SPU2/timers/interrupts/scheduler.
- واجهات عرض حقيقية وحلقة محاكاة كاملة.
- الصوت/المزامنة، ربط المتحكم، حفظ الحالة، بطاقات الذاكرة.
- JIT.

## Build / البناء
### Host tests
```bash
cmake -S . -B build_host -DBUILD_TESTING=ON
cmake --build build_host -j
ctest --test-dir build_host --output-on-failure
```

### Android APK (NDK r30 `30.0.16248370` pinned)
```bash
cd android
./gradlew :app:assembleDebug
```
Windows PowerShell: `cd android; .\gradlew.bat :app:assembleDebug`  
Prebuilt diagnostic APK: [v0.1.0-alpha.4](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.4) (unsigned debug build).

## Known limitations / قيود معروفة
**EN**
- BIOS validation is heuristic (not a full authenticity check).
- ISO import copies files into app storage (SAF streaming planned).
- No automated UI tests yet; the `Android Demo Capture` workflow currently fails at its emulator UI capture step (pre-existing; Android CI `host-tests` and `android-debug-apk` pass).
- Real BIOS boot-path validation requires a user-supplied BIOS and Android device.
- Published `v0.1.0-alpha.4` APK is an unsigned debug diagnostic build, not a signed production release.

**AR**
- تحقق BIOS تقريبي (ليس تحقق أصالة كامل).
- استيراد ISO ينسخ الملفات إلى مساحة التطبيق (دعم SAF streaming مخطط).
- لا توجد اختبارات UI مؤتمتة بعد؛ وWorkflow `Android Demo Capture` يفشل حالياً في خطوة التقاط واجهة المحاكي (فشل سابق؛ بينما ينجح `host-tests` و`android-debug-apk` في Android CI).
- التحقق من مسار إقلاع BIOS الحقيقي يتطلب BIOS من المستخدم وجهاز Android.
- APK المنشور `v0.1.0-alpha.4` بناء debug غير موقع للتشخيص، وليس إصدار إنتاج موقعاً.

## Honest limitation / قيد صريح
**EN:** Completing a full PS2 emulator is a long multi-stage effort. This repo progresses in real, testable increments; it does **not** claim commercial game compatibility yet.  
**AR:** إكمال محاكي PS2 كامل هو عمل طويل متعدد المراحل. هذا المستودع يتقدم بزيادات حقيقية قابلة للاختبار؛ ولا يدّعي توافق ألعاب PS2 التجارية حالياً.
