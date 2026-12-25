# ELF Diagnostics / تشخيص ELF

**EN** — Stage 3 provides a reproducible, host-side diagnostic run for a tiny homebrew-style ELF. This is **not** a commercial game path and does not claim game compatibility.

**AR** — توفر المرحلة 3 تشغيلاً تشخيصياً قابلاً للتكرار على المضيف لـ ELF صغير بأسلوب homebrew. **ليس** هذا مسار ألعاب تجارية ولا يدّعي توافقها.

---

## Generate the sample / توليد العيّنة

```bash
python3 scripts/make_diagnostic_elf.py /tmp/retrops2_sample.elf
```

The generated MIPS32 ELF:
- sets `v0 = 42`;
- polls `INTC_STAT` at `0x1000F000` in a loop;
- contains no proprietary code and is generated locally.

**AR:** العيّنة تضبط `v0 = 42` وتقرأ `INTC_STAT` في حلقة؛ لا تحتوي كوداً محمياً وتُولّد محلياً.

---

## Run it / التشغيل

```bash
cmake -S . -B build_host -DBUILD_TESTING=ON
cmake --build build_host -j
ctest --test-dir build_host --output-on-failure

./build_host/retrops2_elf_diagnostics_cli /tmp/retrops2_sample.elf 200
```

Expected report / التقرير المتوقع:
- `steps=200`, `reachedLimit=true`, `stoppedOnError=false`
- `v0=0x2a`
- `mmio_top:` containing `INTC_STAT`
- `state=3` (`GameLoaded`) and empty `lastError`
- exit code `0`

**AR:** يجب أن يُظهر التقرير 200 خطوة، وتوقفاً نظيفاً، و`v0=0x2a`، و`INTC_STAT` ضمن أعلى وصولات MMIO.

---

## Host test / اختبار المضيف

`test_emulator_diagnostic_elf_sample` in `tests/test_main.cpp` builds the same program in memory and verifies the report fields and `v0=42`. It runs automatically in GitHub Actions.

**AR:** الاختبار `test_emulator_diagnostic_elf_sample` يبني نفس البرنامج في الذاكرة ويتحقق من التقرير و`v0`، ويعمل في CI تلقائياً.

---

## Android / أندرويد

In **Diagnostics**: pick an ELF, then use **Run 10000 (until error)** or **Run loaded ELF/BIOS diagnostic report (50000)**. The same MMIO/top/trace/report views apply.

**AR:** في شاشة التشخيص: اختر ملف ELF ثم شغّل أحد زري التشخيص؛ نفس عروض MMIO/التتبع/التقرير تعمل.

---

## Scope / النطاق

This advances the Stage 3 milestone “ELF homebrew diagnostic run”. It does **not** mean PS2 homebrew compatibility in general, and it does **not** touch commercial games.

**AR:** هذا يغطي بند "تشخيص ELF homebrew" في المرحلة 3، ولا يعني توافق homebrew بشكل عام، ولا يتعلق بالألعاب التجارية.

These diagnostics are included in the [v0.1.0-alpha.3 diagnostic APK](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.3).  
**AR:** هذه التشخيصات متوفرة في [APK Alpha التشخيصي v0.1.0-alpha.3](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.3).
