# Contributing to RetroPS2 / المساهمة في RetroPS2

Thanks for your interest! / شكراً لاهتمامك!

## Project status (important) / حالة المشروع (مهم)
**EN:** RetroPS2 is in early development. It currently provides a real foundation (Android UI, BIOS/ISO import + validation, JNI bridge, memory/EE skeleton, loaders) plus **boot diagnostics** (run summary, MMIO top-access summary, CPU state tracing from reset vector `0xBFC00000`, `nativeGetBootDiagnosticReport`). It **does not run commercial PS2 games yet**.

**AR:** RetroPS2 في تطوير مبكر. يوفر حالياً أساساً حقيقياً (واجهة Android، استيراد/تحقق BIOS/ISO، جسر JNI، خريطة الذاكرة/مفسر EE، loaders) بالإضافة إلى **تشخيصات الإقلاع** (ملخص التشغيل، ملخص أعلى وصول MMIO، تتبع CPU من متجه reset `0xBFC00000`، و `nativeGetBootDiagnosticReport`). **لا يشغل ألعاب PS2 التجارية بعد**.

## Project Phases / مراحل المشروع

| Stage / المرحلة | Focus / التركيز | Status / الحالة |
|---|---|---|
| **0** | Skeleton & UI shell + JNI + CI + Pages | ✅ Done / مكتملة |
| **1** | Foundation: project structure, Android UI, JNI, BIOS/ISO import | ✅ Done / مكتملة |
| **2** | Core foundation: memory map, EE interpreter, ELF, COP0, boot diagnostics, INTC, MMIO | 🔄 In progress / جارية (بانتظار تحقق BIOS حقيقي على جهاز) |
| **3** | Execution loop + scheduler + timers/interrupts (ELF homebrew run) | 🔄 In progress / جارية (بداية) |
| **4** | Graphics: software renderer + Android surface; GLES2 backend | ⏳ Planned / مخطط |
| **5** | System: DMA/VIF/GIF/GS/SPU2/IOP, memory cards/save states | ⏳ Planned / مخطط |
| **6** | Performance: ARMv7/NEON + JIT (after interpreter correctness) | ⏳ Planned / مخطط |

## New/Key API (Stage 2)
- `NativeBridge.nativeGetBootDiagnosticReport(maxMmioItems)` → returns `Emulator::bootDiagnosticReport()` text (run summary + MMIO top-access summary).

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
See `README.md` and `DEVELOPMENT_STATUS.md`.

## Good first contributions / مساهمات مناسبة للبداية
- Host tests for EE/Memory/loader edge cases
- Android UI polish (accessibility, RTL, small screens)
- Documentation improvements (Arabic/English)
- CI/build reliability fixes (with logs)

## Suggested repo topics / وسوم مقترحة
`playstation2` `ps2` `emulator` `android` `android-ndk` `kotlin` `cpp` `cmake` `jni` `emulation` `retro-gaming` `mips` `r5900`