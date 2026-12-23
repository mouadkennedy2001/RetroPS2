# Stage 2 Validation / تحقق المرحلة 2

**EN** — Stage 2 is **code-complete**. The only remaining item is validation with a real PS2 BIOS that you supply and a real Android device. This repository never bundles a BIOS or game.

**AR** — المرحلة 2 **مكتملة برمجياً**. لم يتبقَّ سوى التحقق باستخدام BIOS PS2 حقيقي توفّره أنت، وعلى جهاز Android فعلي. لا يحتوي هذا المستودع على BIOS أو ألعاب.

---

## What is already automated / ما هو مؤتمت بالفعل

- Host test `test_emulator_bios_boot_diagnostics_synthetic`:
  - creates a **synthetic** 4MB BIOS image (validator marker + tiny polling loop at `0xBFC00000`) — **not a real PS2 BIOS**;
  - loads it through `Emulator::loadBios()`;
  - runs `runBiosDiagnosticAndReport()` and checks run summary, CPU state, MMIO top summary and `INTC_STAT` naming;
  - asserts the emulator does not enter `Error`.
- This runs in GitHub Actions (`host-tests`) on every push.

**AR:** اختبار المضيف `test_emulator_bios_boot_diagnostics_synthetic` يبني صورة BIOS **اصطناعية** للتحقق من المسار فقط، ويعمل في CI تلقائياً.

---

## Manual host validation with your own BIOS / تحقق يدوي على المضيف باستخدام BIOS الخاص بك

```bash
cmake -S . -B build_host -DBUILD_TESTING=ON
cmake --build build_host -j
ctest --test-dir build_host --output-on-failure

# Supply the path to a BIOS you legally own; it is read at runtime and never committed.
./build_host/retrops2_bios_diagnostics_cli /path/to/your/own/bios.bin
```

Expected report fields / الحقول المتوقعة في التقرير:

- `steps=50000` or a clean early stop (`reason=...`)
- `stoppedOnError=false`, `exceptions=` recorded
- `mmio_top:` with at least one named register (e.g. `INTC_STAT`)
- `state=2` (`BiosLoaded`), `lastError=` empty
- exit code `0`

**AR:** يجب أن يُظهر التقرير توقفاً نظيفاً، وعدم دخول حالة الخطأ، وجود سجل MMIO مُسمّى، وحالة `BiosLoaded`. لا يعني هذا تشغيل ألعاب تجارية.

---

## Manual device validation / تحقق على الجهاز

1. Build locally, download the debug APK from CI (`RetroPS2-debug-apk` artifact), or download the published [v0.1.0-alpha.1 diagnostic APK](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.1) (unsigned debug build).
2. Install it on your Android device.
3. BIOS Manager → import your own BIOS → select it as active.
4. Open **Diagnostics**.
5. Tap **Init native core**, then **Run active BIOS diagnostic (50000)**.
6. Tap **Show run summary**, **Show trace (last 32)**, **Show boot diagnostic report (MMIO top 24)**.
7. Copy the on-screen output back to the issue/PR.

**AR:** ثبّت APK، استورد BIOS الخاص بك، افتح شاشة التشخيص، شغّل تقرير BIOS النشط، ثم انسخ ملخص التشغيل والتقرير.

---

## Acceptance criteria for Stage 2 = 100% / معايير اعتماد المرحلة 2 بنسبة 100%

- [ ] Host CLI report with **your real BIOS** shows a clean run (no Error state).
- [ ] Same or equivalent diagnostic summary reproduced on a **real Android device**.
- [ ] Results shared publicly in an issue/PR so the claim is auditable.

Until these three boxes are checked with actual output, Stage 2 stays **code-complete / pending validation**, not `100%`. Progress badges (`v0.1.0-alpha` 70%, `v1.0-stable` 4%) are unchanged.

**AR:** قبل توفر نتيجة حقيقية قابلة للتدقيق من BIOS وجهاز فعلي، لا يجوز ادعاء `100%`. تبقى المرحلة 2 "مكتملة برمجياً وبانتظار التحقق".
