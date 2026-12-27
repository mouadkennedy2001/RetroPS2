<p align="center">
  <img src="docs/assets/banner.svg" alt="RetroPS2 banner" width="100%" />
</p>

<p align="center">
  <b>Independent PlayStation 2 emulator project (from scratch)</b><br/>
  <sub>مشروع محاكي PlayStation 2 مستقل (من الصفر)</sub>
</p>

<p align="center">
  <a href="https://github.com/mouadkennedy2001/RetroPS2/actions/workflows/android.yml"><img alt="Android CI" src="https://img.shields.io/github/actions/workflow/status/mouadkennedy2001/RetroPS2/android.yml?branch=main&style=for-the-badge&label=Android%20CI"></a>
  <a href="https://mouadkennedy2001/RetroPS2.github.io/RetroPS2/"><img alt="GitHub Pages" src="https://img.shields.io/badge/GitHub%20Pages-Live-5b3fd1?style=for-the-badge&logo=github"></a>
  <img alt="Status" src="https://img.shields.io/badge/Status-Alpha%20Foundation-f39c12?style=for-the-badge">
  <img alt="v0.1 Alpha Progress" src="https://img.shields.io/badge/v0.1_Alpha_Diagnostic-70%25-f39c12?style=for-the-badge">
  <img alt="v1.0 Stable Progress" src="https://img.shields.io/badge/v1.0_Stable-4%25-8b0000?style=for-the-badge">
  <a href="https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.4"><img alt="Diagnostic Alpha Release" src="https://img.shields.io/badge/Release-v0.1.0--alpha.4-f39c12?style=for-the-badge&logo=github"></a>
  <img alt="License" src="https://img.shields.io/badge/License-MIT-1f8f4e?style=for-the-badge">
</p>

<p align="center">
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=c%2B%2B&logoColor=white">
  <img alt="Kotlin" src="https://img.shields.io/badge/Kotlin-Android-7F52FF?style=flat-square&logo=kotlin&logoColor=white">
  <img alt="Android NDK" src="https://img.shields.io/badge/Android-NDK-3DDC84?style=flat-square&logo=android&logoColor=white">
  <img alt="CMake" src="https://img.shields.io/badge/CMake-Build-064F8C?style=flat-square&logo=cmake&logoColor=white">
  <img alt="ABI" src="https://img.shields.io/badge/ABI-arm64--v8a%20%7C%20armeabi--v7a%20%7C%20x86__64-444?style=flat-square">
  <img alt="Platform" src="https://img.shields.io/badge/Platform-Android-2ea44f?style=flat-square&logo=android&logoColor=white">
  <img alt="PRs Welcome" src="https://img.shields.io/badge/PRs-welcome-brightgreen?style=flat-square">
</p>

<p align="center">
  <a href="#-english">English</a> •
  <a href="#-العربية">العربية</a> •
  <a href="#-screenshots--صور">Screenshots</a> •
  <a href="#-download--التحميل">Download</a> •
  <a href="#-project-phases--مراحل-المشروع">Phases</a> •
  <a href="#-build--البناء">Build</a>
</p>

---

> **⚠️ Transparency / شفافية**
> 
> **EN:** RetroPS2 is in an **alpha foundation** stage and **cannot run commercial PS2 games yet**. What exists today is real groundwork (UI, BIOS/ISO import + validation, JNI bridge, memory/EE skeleton, loaders, boot diagnostics). No fake compatibility claims.
> 
> **AR:** مشروع RetroPS2 حالياً في مرحلة **تأسيسية (Alpha)** و**لا يستطيع تشغيل ألعاب PS2 التجارية بعد**. ما يعمل الآن هو أساس حقيقي (واجهة Android، استيراد BIOS/ISO والتحقق، جسر JNI، خريطة الذاكرة، مفسر EE، loaders، تشخيصات الإقلاع). لا توجد ادعاءات توافق زائفة.

---

## 📊 Progress / التقدم (Real / واقعي)

### A) First diagnostic alpha APK / أول إصدار APK تشخيصي (`v0.1.0-alpha`)
**Progress / التقدم:** **70%** `███████░░░` (near-term / قريب المدى)

| Milestone / المعلم | Status / الحالة |
|---|---|
| Android UI shell + navigation / واجهة Android والتنقل | ✅ |
| BIOS/ISO import + validation + persistence / استيراد BIOS/ISO + تحقق + حفظ | ✅ |
| Native core foundation (memory/EE/ELF/COP0/JNI) / أساس النواة الأصلية | ✅ |
| Boot diagnostics path (reset vector, MMIO, trace, report) / مسار تشخيص الإقلاع | ✅ |
| Android diagnostics workflow / سير عمل التشخيص في Android | ✅ |
| Stage 3 diagnostic controls (wrappers/breakpoints/stop-on-exception/cycle-budget/trace/MMIO/timer/INTC/VBlank clock & EE IRQ) / أدوات تشخيص Stage 3 | ✅ |
| Real BIOS/device validation / تحقق على BIOS وجهاز حقيقي | ⏳ |
| ELF homebrew diagnostic sample + documented run / عينة ELF homebrew وتشغيل موثق | ✅ |
| Tagged diagnostic alpha APK release (`v0.1.0-alpha.4`, unsigned debug build) / إصدار APK Alpha تشخيصي موسوم (بناء debug غير موقع) | ✅ |
| Signed release build + real BIOS/device validation / بناء إصدار موقع + تحقق على BIOS/جهاز حقيقي | ⏳ |

### B) Stable release / الإصدار المستقر (`v1.0-stable`)
**Progress / التقدم:** **4%** `░░░░░░░░░░` (long-term / بعيد المدى)

| Stable milestone / معلم الاستقرار | Status / الحالة |
|---|---|
| Foundation + diagnostics (Stages 0-1 done; Stage 2 code-complete pending real BIOS/device validation) / الأساس + التشخيص (المرحلتان 0-1 مكتملتان؛ المرحلة 2 مكتملة برمجياً بانتظار تحقق BIOS/جهاز حقيقي) | 🔄 |
| Full CPU/system emulation (EE/IOP/VU/DMA/timers/interrupts) / اكتمال محاكاة النظام | ⏳ |
| GS/GPU + audio + input + save states / الرسوميات + الصوت + الإدخال + الحفظ | ⏳ |
| Homebrew compatibility / توافق Homebrew | ⏳ |
| Commercial game compatibility + stability/performance / توافق ألعاب تجارية + ثبات/أداء | ⏳ |

> **Honesty / شفافية:** 70% = near-term **diagnostic alpha APK** readiness, not a playable PS2 emulator.  
> 4% = realistic progress toward a **stable v1.0** with meaningful compatibility. PS2 emulation is a long, staged project.  
> **AR:** 70% تعني قرب **إصدار Alpha تشخيصي**، وليس محاكي PS2 قابل للعب. 4% تعني تقدماً واقعياً نحو **إصدار مستقر v1.0** بتوافق meaningful (عمل طويل المدى).

---

## 🇬🇧 English

### What is RetroPS2?
RetroPS2 is an independent PlayStation 2 emulator project built from scratch. The goal is to grow a real, testable emulator core step by step (correctness first), with an Android-first UI and JNI bridge.

### What works right now (real)
- **Android app UI**: Home / Games / BIOS / Settings / Controllers / Compatibility / About
- **BIOS Manager**: SAF import, size/non-zero/region heuristic validation, active BIOS selection, rescan/remove (app copy only), persistent selection
- **Game Library**: SAF ISO import, basic scan (serial like `SLUS_203.12`, region, size, title fallback), rescan/remove (app copy only), JSON persistence
- **Native JNI bridge**: real calls (init/shutdown/version, BIOS/ISO info, renderer capability report, diagnostics controls)
- **C++ core foundation**:
  - Memory map (RAM/Scratchpad/BIOS, KSEG mirrors, R/W 8/16/32/64)
  - EE interpreter subset with delay slots, basic COP0 exception entry/ERET, trace diagnostics
  - ELF32 loader (PT_LOAD segments, BSS zeroing, entry point)
  - BIOS/ISO validators
  - Boot diagnostics path: load active BIOS + step EE subset from reset vector (`0xBFC00000`) with trace, CPU state, and MMIO top-access summary (`nativeGetBootDiagnosticReport`)
- **Android diagnostics screen**: ELF load/step, BIOS diagnostic run, CPU state, trace, MMIO log, boot diagnostic report
- **Persisted settings**: renderer/resolution/aspect/frame limit/vsync/audio sync
- **Host tests (CTest)**: validators/memory/EE/ELF/interrupts/MMIO/boot diagnostics

### What does NOT work yet (honest)
- Booting/running commercial PS2 games
- Full EE (R5900) / COP0/MMU/VU completeness
- Full IOP, DMA, VIF, GIF, GS, SPU2, timers/interrupts/scheduler behavior
- Real graphics rendering backend (software/GLES2/GLES3) and emulation loop
- Audio output/sync, controller mapping, save states, memory cards
- JIT (comes only after interpreter correctness)

---

## 🇸🇦 العربية

### ما هو RetroPS2؟
RetroPS2 هو مشروع محاكي PlayStation 2 مستقل يُبنى من الصفر. الهدف هو تطوير نواة محاكاة حقيقية وقابلة للاختبار خطوة بخطوة (الأولوية للصحة Correctness)، مع واجهة Android وجسر JNI.

### ما الذي يعمل الآن (حقيقي)
- **واجهة Android**: الرئيسية / الألعاب / BIOS / الإعدادات / المتحكمات / التوافق / حول
- **مدير BIOS**: استيراد عبر SAF، تحقق (الحجم/غير صفري/علامات منطقة تقريبية)، اختيار BIOS نشط، إعادة مسح/حذف (نسخة التطبيق فقط)، حفظ الاختيار
- **مكتبة الألعاب**: استيراد ISO عبر SAF، فحص أساسي (Serial مثل `SLUS_203.12`، المنطقة، الحجم، اسم احتياطي)، إعادة مسح/حذف (نسخة التطبيق فقط)، حفظ JSON
- **جسر JNI حقيقي**: تهيئة/إيقاف/إصدار، معلومات BIOS/ISO، قدرات renderer، أدوات التشخيص
- **أساس نواة C++**:
  - خريطة الذاكرة (RAM/Scratchpad/BIOS، مرايا KSEG، قراءة/كتابة 8/16/32/64)
  - مفسر EE (مجموعة فرعية) مع delay slots واستثناءات COP0 الأساسية وERET وتتبع
  - محمل ELF32 (قطاعات PT_LOAD، تصفير BSS، نقطة الدخول)
  - مدققات BIOS/ISO
  - مسار تشخيص الإقلاع: تحميل BIOS النشط + تنفيذ خطوات EE من متجه reset (`0xBFC00000`) مع trace وحالة CPU وملخص أعلى وصول MMIO (`nativeGetBootDiagnosticReport`)
- **شاشة تشخيص Android**: تحميل/تشغيل ELF، تشغيل تشخيص BIOS، حالة CPU، trace، سجل MMIO، تقرير تشخيص الإقلاع
- **إعدادات محفوظة**: renderer/resolution/aspect/frame limit/vsync/audio sync
- **اختبارات مضيف (CTest)**: مدققات/ذاكرة/EE/ELF/مقاطعات/MMIO/تشخيص الإقلاع

### ما الذي لا يعمل بعد (بصراحة)
- تشغيل ألعاب PS2 التجارية
- اكتمال EE (R5900) / COP0/MMU/VU
- اكتمال IOP, DMA, VIF, GIF, GS, SPU2, timers/interrupts/scheduler
- واجهة عرض رسومي حقيقية (software/GLES2/GLES3) وحلقة تشغيل كاملة
- الصوت/المزامنة، ربط المتحكم، save states، بطاقات الذاكرة
- JIT (بعد صحة المفسر فقط)

---

## 📸 Screenshots / صور

| Home | BIOS Manager | Game Library |
|---|---|---|
| ![Home UI](docs/assets/ui-home.svg) | ![BIOS Manager UI](docs/assets/ui-bios.svg) | ![Game Library UI](docs/assets/ui-games.svg) |

> These are UI mockups/direction assets in the repo (not proof of game compatibility). Real Android emulator captures can be produced by the [Android Demo Capture workflow](https://github.com/mouadkennedy2001/RetroPS2/actions/workflows/android-demo.yml) (its emulator UI capture step currently fails; `host-tests` and `android-debug-apk` in Android CI pass).  
> هذه صور توضيحية لواجهة المشروع (وليست دليلاً على تشغيل الألعاب). يمكن توليد لقطات Android حقيقية عبر Workflow الخاص بالعرض (خطوة التقاط واجهة المحاكي تفشل حالياً؛ بينما ينجح `host-tests` و`android-debug-apk` في Android CI).

---

## 📦 Download (Diagnostic Alpha) / التحميل (Alpha تشخيصي)

- **Release:** [v0.1.0-alpha.4](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.4) — pre-release, **unsigned debug APK**, diagnostic build only.
- **Direct APK:** [RetroPS2-v0.1.0-alpha.4-debug.apk](https://github.com/mouadkennedy2001/RetroPS2/releases/download/v0.1.0-alpha.4/RetroPS2-v0.1.0-alpha.4-debug.apk) (`arm64-v8a`, `armeabi-v7a`, `x86_64`).

**EN:** This APK is for UI/BIOS/ISO/diagnostics bring-up only. It is **not** a signed production release and **cannot run commercial PS2 games**.  
**AR:** هذا APK مخصص لتجربة الواجهة/BIOS/ISO/التشخيص فقط. **ليس** إنتاجاً موقعاً و**لا يشغل ألعاب PS2 التجارية**.

---

## 🧭 Project Phases / مراحل المشروع

RetroPS2 is built in numbered stages. Each stage must ship testable code before moving on; no fake "playable" claims.  
يتم بناء RetroPS2 على مراحل مرقمة. كل مرحلة يجب أن تنتج كوداً قابلاً للاختبار قبل الانتقال للتالية.

| Stage / المرحلة | Focus / التركيز | Status / الحالة |
|---|---|---|
| **0** | Skeleton & UI shell + JNI + CI + Pages | ✅ Done / مكتملة |
| **1** | Foundation: project structure, Android UI, JNI, BIOS/ISO import flows | ✅ Done / مكتملة |
| **2** | Core foundation: memory map, EE interpreter, ELF loader, COP0 exceptions, **boot diagnostics path**, INTC/timers, MMIO logging, host tests | 🔄 Code-complete (synthetic-BIOS path tested on host; manual real-BIOS/device validation pending — see [validation protocol](docs/STAGE2_VALIDATION.md)) / مكتملة برمجياً (مسار BIOS اصطناعي مُختبر على المضيف؛ تحقق يدوي بـBIOS حقيقي وجهاز قيد الانتظار — انظر [بروتوكول التحقق](docs/STAGE2_VALIDATION.md)) |
| **3** | Execution loop + scheduler + timers/interrupt controller (ELF homebrew diagnostic run) | 🔄 In progress (diagnostics: one-call BIOS report + multi-breakpoints + stop-on-exception + trace/cycle-budget/capacity/event-filter/full-export controls + timer prescalers/flags + INTC raise + diagnostic VBlank clock & EE IRQ routing + MMIO timer→INTC→EE interrupt path & timer status + INTC line naming/acknowledge/mask controls + reproducible ELF sample + MMIO filtering/expanded names) / جارية (تشخيصات: تقرير BIOS بنداء واحد + نقاط توقف متعددة + إيقاف عند الاستثناء + أدوات التتبع وميزانية الدورات والسعة وتصفية الأحداث والتصدير الكامل + مقياسات وأعلام المؤقتات + رفع INTC وتسمية الخطوط وإقرارها/قناعها + ساعة VBlank تشخيصية وتوجيه مقاطعاتها إلى EE + مسار مقاطعة المؤقت من MMIO إلى EE وحالة المؤقتات + عيّنة ELF قابلة للتكرار + تصفية MMIO وتوسيع أسماء السجلات) |
| **4** | Graphics: software framebuffer + Android surface; GLES2 backend | ⏳ Planned / مخطط |
| **5** | System completeness: DMA/VIF/GIF/GS/SPU2/IOP, memory cards/save states | ⏳ Planned / مخطط |
| **6** | Performance: ARMv7/NEON optimizations + JIT (after interpreter correctness) | ⏳ Planned / مخطط |

Details / التفاصيل: [DEVELOPMENT_STATUS.md](DEVELOPMENT_STATUS.md) • [docs/ROADMAP.md](docs/ROADMAP.md) • [Stage 2 validation](docs/STAGE2_VALIDATION.md) • [ELF diagnostics](docs/ELF_DIAGNOSTICS.md) • [MMIO diagnostics](docs/MMIO_DIAGNOSTICS.md) • [Trace diagnostics](docs/TRACE_DIAGNOSTICS.md) • [VBlank diagnostics](docs/VBLANK_DIAGNOSTICS.md)

---

## 🗺️ Roadmap (short) / خارطة الطريق (مختصرة)

- [x] Project skeleton + Android UI + JNI + BIOS/ISO import flows / هيكل المشروع + واجهة Android + JNI + تدفقات BIOS/ISO
- [x] Memory map foundation + EE interpreter skeleton / أساس خريطة الذاكرة + هيكل مفسر EE
- [x] ELF32 loader + basic tests / محمل ELF32 + اختبارات أساسية
- [x] ELF diagnostics screen, EE stepping, CPU state, and trace view / شاشة تشخيص ELF + خطوات EE + حالة CPU + trace
- [x] Expanded EE subset, delay slots, and basic COP0 diagnostics / توسيع تعليمات EE + delay slots + تشخيص COP0
- [x] COP0 exception entry/return (SYSCALL/BREAK/RI, EXL/EIE, ERET) + tests / استثناءات COP0 وERET + اختبارات
- [x] Active-BIOS load + EE stepping diagnostics path / تحميل BIOS النشط + تشخيص خطوات EE
- [x] Simplified INTC + EE timers + EE interrupt delivery + host tests / INTC مبسط + مؤقتات EE + تسليم المقاطعات + اختبارات
- [x] Boot diagnostics path: MMIO top-access summary + CPU state tracing / تشخيص الإقلاع: ملخص MMIO + تتبع CPU
- [x] Boot diagnostic report wired to Android Diagnostics + host test / ربط تقرير تشخيص الإقلاع بواجهة Android + اختبار مضيف
- [x] One-call BIOS diagnostic report (native/JNI/Android) / تقرير تشخيص BIOS بنداء واحد (native/JNI/Android)
- [x] EE breakpoint diagnostics (core/JNI/Android Diagnostics) / نقاط توقف EE للتشخيص (core/JNI/واجهة Android)
- [x] Generic/ELF diagnostic report wrappers (core/JNI/Android) / أغلفة تقارير تشخيص عامة/ELF (core/JNI/Android)
- [x] Stop-on-exception diagnostic option (core/test) / خيار إيقاف عند الاستثناء (core/test)
- [x] Stop-on-exception wired into report wrappers + JNI/Android button / ربط الإيقاف عند الاستثناء بأغلفة التقارير + JNI/زر Android
- [x] Trace controls: clear/drop counters + unified traceText + JNI/Android button / أدوات التتبع: مسح + عدّاد إسقاط + نص موحّد + زر Android
- [x] EE cycle budget in diagnostic runner + JNI/Android button + host test / ميزانية دورات EE في مشغّل التشخيص + JNI/زر Android + اختبار مضيف
- [x] Multiple EE breakpoints (add/remove/list) + JNI/Android controls + host test / نقاط توقف EE متعددة (إضافة/إزالة/عرض) + JNI/أزرار Android + اختبار مضيف
- [x] Reproducible ELF homebrew diagnostic sample + host CLI + host test / عيّنة ELF homebrew تشخيصية قابلة للتكرار + CLI مضيف + اختبار مضيف
- [x] MMIO known/unknown statistics + known-only log filter + JNI/Android buttons + host test / إحصاء MMIO معروف/غير معروف + عرض المعروف فقط + JNI/أزرار Android + اختبار مضيف
- [x] EE timer prescalers (CLKS), MODE COF/CMPE flags, single-shot compare IRQ + host test / مقياسات توقيت EE (CLKS) + أعلام MODE + مقاطعة مقارنة لمرة واحدة + اختبار مضيف
- [x] Trace capacity control + manual INTC raise/status diagnostics + JNI/Android buttons + host test / التحكم بسعة التتبع + رفع/عرض حالة INTC يدويًا + JNI/أزرار Android + اختبار مضيف
- [x] Trace events filter + expanded MMIO register naming (GS/IPU/MCH/VIF/SIF/DMAC) + JNI/Android button + host test / تصفية أحداث التتبع + توسيع أسماء سجلات MMIO + JNI/زر Android + اختبار مضيف
- [x] Full trace export controls (`traceExportText` / `nativeExportTrace`) + JNI/Android buttons + host test / تصدير كامل للتتبع + JNI/أزرار Android + اختبار مضيف
- [x] Optional cycle-driven VBlank diagnostic clock (`setVBlankEnabled` / `nativeGetVBlankStatus`) + JNI/Android buttons + host test / ساعة VBlank تشخيصية اختيارية بدورات EE + JNI/أزرار Android + اختبار مضيف
- [x] VBlank INTC → EE Cause.IP diagnostic routing + `schedulerStatusText()` / `nativeGetSchedulerStatus` + Android button + host test / توجيه VBlank من INTC إلى EE Cause.IP تشخيصياً + حالة المجدول/المقاطعات + زر Android + اختبار مضيف
- [x] MMIO timer → INTC → EE interrupt end-to-end diagnostic + `eeTimerStatusText()` / `nativeGetTimerStatus` + Android button + host test / مسار مقاطعة المؤقت من MMIO إلى EE + حالة المؤقتات + زر Android + اختبار مضيف
- [x] Full INTC line naming (`intcLineName`, `intc_lines=`) + `nativeAcknowledgeIntcLine` / `nativeSetIntcMask` + Android controls + host test / تسمية خطوط INTC الكاملة + إقرار الخطوط وتعليم/مسح القناع + أزرار Android + اختبار مضيف
- [ ] Validate BIOS diagnostics path on a real BIOS image + Android device / تحقق على BIOS حقيقي + جهاز Android
- [ ] Complete BIOS boot path + execution loop diagnostics / إكمال مسار إقلاع BIOS + تشخيص حلقة التنفيذ
- [ ] Broader homebrew coverage beyond the tiny diagnostic sample (not commercial games) / تغطية أوسع لـ homebrew تتجاوز العيّنة التشخيصية الصغيرة (وليس ألعاب تجارية)
- [ ] GS software renderer + frame presentation / عارض GS برمجي + عرض الإطارات
- [ ] Timers/interrupts/DMA/VIF/GIF/SPU2/IOP / المؤقتات/المقاطعات/DMA/VIF/GIF/SPU2/IOP
- [ ] Save states / memory cards / controller mapping / حفظ الحالة / بطاقات الذاكرة / ربط المتحكم
- [ ] ARMv7 optimizations + JIT (after correctness) / تحسينات ARMv7 + JIT (بعد الصحة)

---

## 🛠️ Build / البناء

### Android (Debug APK)
Requirements: Android SDK (platform 34, build-tools 34+, CMake 3.22.1) + **NDK r30 (`30.0.16248370`)** + JDK 17. The NDK version is pinned in `android/app/build.gradle` and installed by CI workflows.

```bash
cd android
./gradlew :app:assembleDebug
```

Windows PowerShell (if your NDK is outside the Android SDK, point to it in gitignored `android/local.properties`):
```powershell
# android/local.properties — escape Windows backslashes!
# sdk.dir=D:\\Android\\Sdk
# ndk.dir=C:\\path\\to\\android-ndk-r30
cd android
.\gradlew.bat :app:assembleDebug
```

APK output: `android/app/build/outputs/apk/debug/app-debug.apk` (includes `libretrops2_core.so` for `arm64-v8a`, `armeabi-v7a`, `x86_64`).

> **Note / ملاحظة:** A successful APK build verifies compilation and packaging only; it is **not** proof of real BIOS/device boot validation. / نجاح بناء APK يتحقق من الترجمة والتغليف فقط، وليس دليلاً على تحقق الإقلاع على BIOS/جهاز حقيقي.

### Host tests (CMake + C++ compiler)
```bash
cmake -S . -B build_host -DBUILD_TESTING=ON
cmake --build build_host -j
ctest --test-dir build_host --output-on-failure
```

---

## 📁 Project Structure / هيكل المشروع

```text
RetroPS2/
  android/      # Kotlin app + JNI bridge
  core/         # EE/IOP/VU/GS/SPU2/DMA/scheduler/memory/system (foundation/stubs)
  bios/         # BIOS validation
  loader/       # ISO/ELF loaders
  graphics/     # software/opengles/common (planned)
  audio/        # audio backend (planned)
  input/        # input (planned)
  save/         # save states/memcards (planned)
  jit/          # JIT (planned, after correctness)
  tests/        # host tests
  docs/         # GitHub Pages + assets
  .github/      # CI workflows
```

---

## 🔒 Legal / قانوني
- **No PS2 BIOS included** and no BIOS download/linking.
- **No commercial games included**.
- You must use legally obtained BIOS and game dumps.
- لا يتم تضمين BIOS أو ألعاب تجارية، ويجب استخدام ملفات قانونية يملكها المستخدم.

---

## 🤝 Contributing / المساهمة
See [CONTRIBUTING.md](CONTRIBUTING.md).  
PRs are welcome for small, testable, honest improvements.

**Suggested GitHub topics/tags (for repo discoverability):**  
`playstation2` `ps2` `emulator` `android` `android-ndk` `kotlin` `cpp` `cmake` `jni` `retro-gaming` `homebrew` `emulation` `mips` `r5900` `arm64` `armv7`

---

## 📚 Docs / الوثائق
- [docs/ROADMAP.md](docs/ROADMAP.md) — roadmap / خارطة الطريق
- [DEVELOPMENT_STATUS.md](DEVELOPMENT_STATUS.md) — detailed status / الحالة التفصيلية
- [CONTRIBUTING.md](CONTRIBUTING.md) — contribution rules / قواعد المساهمة
- [docs/STAGE2_VALIDATION.md](docs/STAGE2_VALIDATION.md) — Stage 2 manual BIOS/device validation protocol / بروتوكول تحقق المرحلة 2
- [docs/ELF_DIAGNOSTICS.md](docs/ELF_DIAGNOSTICS.md) — reproducible ELF diagnostic sample / عيّنة ELF تشخيصية
- [docs/MMIO_DIAGNOSTICS.md](docs/MMIO_DIAGNOSTICS.md) — MMIO known/unknown diagnostics / تشخيص MMIO
- [docs/TRACE_DIAGNOSTICS.md](docs/TRACE_DIAGNOSTICS.md) — trace buffer, event filter & export / التتبع وتصفية الأحداث والتصدير
- [docs/VBLANK_DIAGNOSTICS.md](docs/VBLANK_DIAGNOSTICS.md) — diagnostic VBlank clock, INTC lines & EE IRQ routing / ساعة VBlank التشخيصية وخطوط INTC وتوجيه المقاطعات إلى EE
- [docs/index.html](docs/index.html) — GitHub Pages page source

## License
MIT — see [LICENSE](LICENSE).
