# MMIO Diagnostics / تشخيص MMIO

**EN** — Stage 3 now separates **known/stubbed** MMIO accesses from **unknown/unmapped** ones. This is a diagnostic view for boot-path bring-up, not a full PS2 hardware model.

**AR** — تفصل المرحلة 3 الآن بين وصولات MMIO **المعروفة/المُستبدلة (stub)** ووصولات **غير المعروفة/غير المعيّنة**. هذا عرض تشخيصي لمسار الإقلاع، وليس نموذجاً كاملاً لعتاد PS2.

---

## Host API / واجهة المضيف

```cpp
size_t mmioAccessCount() const;      // total logged accesses
size_t mmioUnknownCount() const;     // accesses with known == false
std::string mmioStatisticsText() const;
std::string mmioLogText(size_t maxItems = 64, bool knownOnly = false) const;
```

`mmioStatisticsText()` prints:

```text
mmio_count=<total> known=<known> unknown=<unknown> dropped=<dropped>
```

`mmioLogText(maxItems, true)` keeps only known accesses in both `mmio_top:` and the detail lines, and prints:

```text
mmio_count=<total> known=<known> shown=<detail lines> dropped=<dropped>
```

The default `mmioLogText(maxItems)` output is unchanged (`mmio_count=<total> dropped=<dropped>`), so existing reports stay stable.

**AR:** نص الإحصاء يعرض العدد الكلي والمعروف وغير المعروف والمسقوط. عند تمرير `knownOnly=true` تُخفى العناوين غير المعروفة من `mmio_top:` ومن التفاصيل، مع بقاء التقرير الافتراضي دون تغيير.

---

## Host test / اختبار المضيف

`test_emulator_known_mmio_filter` in `tests/test_main.cpp` runs a tiny ELF that performs:

1. `LW r3,0(r1)` with `r1 = 0x1000F000` → known `INTC_STAT`;
2. `LW r4,0(r2)` with `r2 = 0xDEADBEEF` → unknown/unmapped.

It verifies counts, statistics text, that the default log keeps both accesses, and that the known-only log hides `0xDEADBEEF` while keeping `INTC_STAT`. It runs automatically in GitHub Actions.

**AR:** الاختبار `test_emulator_known_mmio_filter` ينفّذ قراءة معروفة وأخرى غير معروفة، ثم يتحقق من العدّادات ومن أن العرض المعروف يُخفي العنوان غير المعروف ويحتفظ بـ`INTC_STAT`. يعمل تلقائياً في CI.

---

## Android / أندرويد

New **Diagnostics** buttons / أزرار تشخيص جديدة:

- **Show MMIO statistics** → `nativeGetMmioStatistics()`
- **Show known MMIO only (last 64)** → `nativeGetKnownMmioLog(64)`

Existing **Show MMIO log (last 64)** still shows everything, including unknown accesses.

**AR:** زر "Show MMIO statistics" يعرض الإحصاء، وزر "Show known MMIO only" يعرض المعروف فقط. الزر القديم لا يزال يعرض الكل.

---

## Expanded register names / توسيع أسماء السجلات

The report now names additional commonly polled EE-visible registers (stubbed read/write storage only): `GS_PMODE`, `GS_SMODE1`, `GS_SMODE2`, `GS_SRFSH`, `GS_SYNCH1`, `GS_SYNCH2`, `GS_SYNCV`, `GS_SIGLBLID`, `IPU_CMD`, `IPU_CTRL`, `IPU_BP`, `IPU_TOP`, `MCH_RICM`, `MCH_DRD`, `SBUS_F180`, `SIF_SB_SMFLG`, `VIF0/VIF1_FBRST`, `VIF0/VIF1_MARK`, `VIF0/VIF1_CYCLE`, `VIF0/VIF1_MODE`, plus GIF/SIF/DMAC registers. Host test `test_emulator_trace_events_filter_and_mmio_names` verifies `GS_SIGLBLID`, `MCH_RICM` and `IPU_CMD` naming.

**AR:** أصبحت التقارير تسمّي سجلات إضافية شائعة (تخزين stub للقراءة/الكتابة فقط)، ويغطيها الاختبار `test_emulator_trace_events_filter_and_mmio_names`.

---

## Scope / النطاق

Filtering and register naming change **what the diagnostic report shows**. They do not add a new device model, do not make unknown addresses valid, and do not imply game compatibility.

**AR:** التصفية وتسمية السجلات تغيّران **ما يعرضه التقرير فقط**. لا تضيفان نموذج جهاز جديداً، ولا تجعلان العنوان غير المعروف صالحاً، ولا تعنيان توافق ألعاب.

These diagnostics are included in the [v0.1.0-alpha.1 diagnostic APK](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.1).  
**AR:** هذه التشخيصات متوفرة في [APK Alpha التشخيصي v0.1.0-alpha.1](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.1).
