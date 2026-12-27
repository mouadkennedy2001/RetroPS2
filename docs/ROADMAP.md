# RetroPS2 Roadmap / خارطة الطريق

> **EN:** This roadmap is honest and staged. RetroPS2 does **not** run commercial PS2 games yet.  
> **AR:** هذه خارطة طريق واقعية ومرحلية. مشروع RetroPS2 **لا يشغل** ألعاب PS2 التجارية بعد.

**Progress / التقدم (real):** `v0.1.0-alpha` diagnostic APK = **70%** (`███████░░░`) | `v1.0-stable` meaningful compatibility = **4%** (`░░░░░░░░░░`).  
**AR:** تقدم واقعي: إصدار Alpha تشخيصي 70%، والإصدار المستقر v1.0 (توافق فعلي) 4% فقط.  
**Diagnostic alpha APK / APK Alpha تشخيصي:** [v0.1.0-alpha.4](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.4) (unsigned debug build, diagnostics only / بناء debug غير موقع للتشخيص فقط).

## Stages / المراحل

## Stage 0 — Skeleton & UI Shell / الهيكل والواجهة
**Status / الحالة:** ✅ Done / مكتملة

**EN**
- Android app shell (Home/Games/BIOS/Settings/Controllers/Compatibility/About)
- JNI bridge
- CI workflows + GitHub Pages

**AR**
- هيكل تطبيق Android (الرئيسية/الألعاب/BIOS/الإعدادات/المتحكمات/التوافق/حول)
- جسر JNI
- CI + صفحات GitHub

---

## Stage 1 — Foundation / الأساس
**Status / الحالة:** ✅ Done / مكتملة

**EN**
- BIOS import/validation/selection (SAF, app-private copy)
- ISO import/scan/library persistence
- Honest "boot unavailable" behavior

**AR**
- استيراد/تحقق/اختيار BIOS (SAF، نسخة خاصة بالتطبيق)
- استيراد/فحص ISO وحفظ المكتبة
- سلوك صريح: الإقلاع غير متاح حالياً

---

## Stage 2 — Core Foundation + Boot Diagnostics / أساس النواة + تشخيص الإقلاع
**Status / الحالة:** 🔄 Code-complete (pending real BIOS/device validation) / مكتملة برمجياً (بانتظار تحقق BIOS/جهاز حقيقي)

**EN (done)**
- Memory map (RAM/Scratchpad/BIOS, KSEG mirrors, R/W 8/16/32/64)
- EE interpreter subset + delay slots
- ELF32 loader + tests
- COP0 basic exception/ERET handling
- Simplified INTC + EE timers + interrupt delivery
- MMIO logging + top-access summary
- Boot diagnostics path (`0xBFC00000`) + `nativeGetBootDiagnosticReport`
- Android Diagnostics screen + host tests
- Synthetic-BIOS end-to-end host test + `retrops2_bios_diagnostics_cli` manual helper (see [STAGE2_VALIDATION.md](STAGE2_VALIDATION.md))

**AR (منجز)**
- خريطة الذاكرة (RAM/Scratchpad/BIOS، مرايا KSEG، قراءة/كتابة 8/16/32/64)
- مجموعة فرعية من مفسر EE + delay slots
- محمل ELF32 + اختبارات
- معالجة أساسية لاستثناءات COP0 وERET
- نموذج مبسط لـ INTC + مؤقتات EE + تسليم المقاطعات
- تسجيل MMIO + ملخص أعلى الوصولات
- مسار تشخيص الإقلاع (`0xBFC00000`) + `nativeGetBootDiagnosticReport`
- شاشة التشخيص Android + اختبارات المضيف
- اختبار مضيف شامل بصورة BIOS اصطناعية + أداة `retrops2_bios_diagnostics_cli` (انظر [STAGE2_VALIDATION.md](STAGE2_VALIDATION.md))

**Remaining / المتبقي**
- Validate on a real PS2 BIOS image (user-supplied) and Android device / التحقق على BIOS PS2 حقيقي (من المستخدم) وعلى جهاز Android — see [STAGE2_VALIDATION.md](STAGE2_VALIDATION.md). **No real output supplied yet; Stage 2 stays pending, not 100%.** / لم تُرسل نتائج حقيقية بعد؛ المرحلة 2 تبقى بانتظار التحقق وليست 100%.

---

## Stage 3 — Execution Loop & Scheduler / حلقة التنفيذ والمجدول
**Status / الحالة:** 🔄 In progress / جارية (diagnostics implemented; full execution loop & scheduler pending / التشخيصات منفذة؛ حلقة التنفيذ والمجدول الكاملان قيد الانتظار)

**EN (done so far)**
- One-call BIOS diagnostic report (`runBiosDiagnosticAndReport`) across core/JNI/Android
- EE breakpoint support for diagnostic runs (`setBreakpoint/clearBreakpoint`) + JNI/Android controls + host test
- Generic/ELF diagnostic report wrappers (`runDiagnosticAndReport`, `runElfDiagnosticAndReport`) + JNI/Android button + host test
- Stop-on-exception diagnostic option (`runEEDiagnostic(..., stopOnException)`) + host test
- Stop-on-exception param on report wrappers (`runDiagnosticAndReport` / `runBiosDiagnosticAndReport` / `runElfDiagnosticAndReport`) + JNI/NativeBridge + Android Diagnostics button + host test
- Long-run trace controls: clear/drop counters + unified `traceText()` + JNI/NativeBridge + Android button + host test
- EE cycle budget: `runEEDiagnostic(..., maxCycles)` + `RunSummary::cyclesExecuted` + JNI/NativeBridge + Android button + host test
- Multiple EE breakpoints (add/remove/list) + JNI/NativeBridge + Android buttons + host test
- Reproducible ELF diagnostic sample + host CLI + host test (see [ELF_DIAGNOSTICS.md](ELF_DIAGNOSTICS.md))
- MMIO known/unknown statistics + known-only log filter + JNI/NativeBridge + Android buttons + host test (see [MMIO_DIAGNOSTICS.md](MMIO_DIAGNOSTICS.md))
- EE timer prescalers (CLKS 1/1..1/1024), MODE COF/CMPE flags, single-shot compare IRQ + host test
- Trace capacity control (`setTraceMax/traceMax`) + manual INTC raise/status (`intcRaise/intcStatusText`) + JNI/NativeBridge + Android buttons + host test
- Trace events filter (`traceText(..., eventsOnly)` / `nativeGetTraceEvents`) + expanded MMIO register naming (GS/IPU/MCH/VIF/SIF/DMAC) + JNI/NativeBridge + Android button + host test
- Full trace export (`traceExportText(maxItems=0, eventsOnly)` / `nativeExportTrace`) + JNI/NativeBridge + Android export buttons + host test (see [TRACE_DIAGNOSTICS.md](TRACE_DIAGNOSTICS.md))
- Optional cycle-driven VBlank diagnostic clock (`setVBlankEnabled` / `nativeGetVBlankStatus`) + JNI/NativeBridge + Android buttons + host test (see [VBLANK_DIAGNOSTICS.md](VBLANK_DIAGNOSTICS.md))
- Diagnostic INTC → EE Cause.IP routing for VBlank lines (IP3/IP4) + `schedulerStatusText()` / `nativeGetSchedulerStatus` + Android button + host test
- MMIO timer → INTC → EE interrupt end-to-end diagnostic + `eeTimerStatusText()` / `nativeGetTimerStatus` + Android button + host test
- Full INTC line naming (`intcLineName`, `intc_lines=`) + `nativeAcknowledgeIntcLine()` / `nativeSetIntcMask()` + Android buttons + host test

**EN (remaining)**
- More complete EE execution loop integration (cycle budget is available, full scheduler alignment is not)
- Accurate timer clock gating/edge cases, video-accurate automatic interrupt sources and real PS2 INTC→EE routing (configurable diagnostic VBlank clock and simplified IP mapping are in place)
- Broader MMIO device behavior beyond named stubs / known-only filtering
- Broader homebrew coverage beyond the tiny diagnostic sample (not commercial games)

**AR (منجز حتى الآن)**
- تقرير تشخيص BIOS بنداء واحد (`runBiosDiagnosticAndReport`) عبر core/JNI/Android
- دعم نقاط توقف EE للتشغيل التشخيصي (`setBreakpoint/clearBreakpoint`) + JNI/أزرار Android + اختبار مضيف
- أغلفة تقرير تشخيص عامة/ELF (`runDiagnosticAndReport`, `runElfDiagnosticAndReport`) + JNI/زر Android + اختبار مضيف
- خيار إيقاف عند الاستثناء (`runEEDiagnostic(..., stopOnException)`) + اختبار مضيف
- تمرير خيار الإيقاف عند الاستثناء إلى أغلفة التقارير (`runDiagnosticAndReport` / `runBiosDiagnosticAndReport` / `runElfDiagnosticAndReport`) + JNI/NativeBridge + زر Android + اختبار مضيف
- أدوات تتبع للتشغيلات الطويلة: مسح + عدّاد إسقاط + `traceText()` موحّد + JNI/NativeBridge + زر Android + اختبار مضيف
- ميزانية دورات EE: `runEEDiagnostic(..., maxCycles)` + `RunSummary::cyclesExecuted` + JNI/NativeBridge + زر Android + اختبار مضيف
- نقاط توقف EE متعددة (إضافة/إزالة/عرض) + JNI/NativeBridge + أزرار Android + اختبار مضيف
- عيّنة ELF تشخيصية قابلة للتكرار + CLI مضيف + اختبار مضيف (انظر [ELF_DIAGNOSTICS.md](ELF_DIAGNOSTICS.md))
- إحصاء MMIO معروف/غير معروف + عرض المعروف فقط + JNI/NativeBridge + أزرار Android + اختبار مضيف (انظر [MMIO_DIAGNOSTICS.md](MMIO_DIAGNOSTICS.md))
- مقياسات توقيت EE (CLKS 1/1..1/1024) + أعلام COF/CMPE في MODE + مقاطعة مقارنة لمرة واحدة + اختبار مضيف
- التحكم بسعة التتبع (`setTraceMax/traceMax`) + رفع/عرض حالة INTC يدويًا (`intcRaise/intcStatusText`) + JNI/NativeBridge + أزرار Android + اختبار مضيف
- تصفية أحداث التتبع (`traceText(..., eventsOnly)` / `nativeGetTraceEvents`) + توسيع أسماء سجلات MMIO (GS/IPU/MCH/VIF/SIF/DMAC) + JNI/NativeBridge + زر Android + اختبار مضيف
- التصدير الكامل للتتبع (`traceExportText(maxItems=0, eventsOnly)` / `nativeExportTrace`) + JNI/NativeBridge + أزرار Android + اختبار مضيف (انظر [TRACE_DIAGNOSTICS.md](TRACE_DIAGNOSTICS.md))
- ساعة VBlank تشخيصية اختيارية بدورات EE (`setVBlankEnabled` / `nativeGetVBlankStatus`) + JNI/NativeBridge + أزرار Android + اختبار مضيف (انظر [VBLANK_DIAGNOSTICS.md](VBLANK_DIAGNOSTICS.md))
- توجيه تشخيصي لخطوط VBlank من INTC إلى EE Cause.IP (IP3/IP4) + `schedulerStatusText()` / `nativeGetSchedulerStatus` + زر Android + اختبار مضيف
- مسار مقاطعة المؤقت من MMIO إلى INTC ثم EE + `eeTimerStatusText()` / `nativeGetTimerStatus` + زر Android + اختبار مضيف
- تسمية خطوط INTC الكاملة (`intcLineName`، `intc_lines=`) + إقرار الخطوط وتعليم/مسح القناع (`nativeAcknowledgeIntcLine` / `nativeSetIntcMask`) + أزرار Android + اختبار مضيف

**AR (المتبقي)**
- تكامل أكمل لحلقة تنفيذ EE (ميزانية الدورات متوفرة، لكن المحاذاة الكاملة للمجدول لم تكتمل)
- دقة بوابات/حالات المؤقتات الحدّية ومصادر المقاطعات التلقائية الدقيقة لفيديو PS2 والتوجيه الحقيقي لـ INTC→EE (تتوفر ساعة VBlank تشخيصية قابلة للضبط وتوجيه مبسّط إلى Cause.IP)
- سلوك أوسع لأجهزة MMIO تتجاوز الستubs المسماة وعرض المعروف فقط
- تغطية أوسع لـ homebrew تتجاوز العيّنة التشخيصية الصغيرة (وليس ألعاب تجارية)

---

## Stage 4 — Graphics / الرسوميات
**Status / الحالة:** ⏳ Planned / مخطط

**EN**
- Software framebuffer renderer + Android surface
- GS/VIF/GIF path (minimal)
- GLES2 backend (capability-checked)

**AR**
- عارض framebuffer برمجي + سطح Android
- مسار GS/VIF/GIF (بحد أدنى)
- واجهة GLES2 (مع فحص القدرات)

---

## Stage 5 — System Completeness / اكتمال النظام
**Status / الحالة:** ⏳ Planned / مخطط

**EN**
- DMA/VIF/GIF/GS/SPU2/IOP foundations
- Controller input mapping
- Save states / memory cards
- Compatibility DB from real tests only

**AR**
- أساس DMA/VIF/GIF/GS/SPU2/IOP
- ربط إدخال المتحكم
- حفظ الحالة / بطاقات الذاكرة
- قاعدة توافق من اختبارات حقيقية فقط

---

## Stage 6 — Performance / الأداء
**Status / الحالة:** ⏳ Planned / مخطط

**EN**
- ARMv7/NEON optimizations
- JIT (only after interpreter correctness)

**AR**
- تحسينات ARMv7/NEON
- JIT (فقط بعد صحة المفسر)

## Definition of Done (global) / معيار الاكتمال (عام)
**EN:** A stage is "done" only when code is implemented, tested (host/CI where possible), documented honestly, and does not claim unsupported game compatibility.

**AR:** تُعتبر المرحلة "مكتملة" فقط عندما يكون الكود منفذاً ومختبراً (host/CI عندما أمكن) وموثقاً بصدق، وبدون ادعاء توافق ألعاب غير مدعوم.