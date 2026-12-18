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

## Scope / النطاق

Filtering changes **what the diagnostic report shows**. It does not add a new device model, does not make unknown addresses valid, and does not imply game compatibility.

**AR:** التصفية تغيّر **ما يعرضه التقرير فقط**. لا تضيف نموذج جهاز جديداً، ولا تجعل العنوان غير المعروف صالحاً، ولا تعني توافق ألعاب.
