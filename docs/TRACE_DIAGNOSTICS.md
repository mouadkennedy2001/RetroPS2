# Trace Diagnostics / تشخيص التتبع

**EN** — Stage 3 adds bounded EE execution tracing for long BIOS/ELF bring-up runs: a ring buffer with a configurable capacity, drop tracking, event filtering, and full export of retained entries. This is a **diagnostic view**, not a disassembler or a full execution loop.

**AR** — تضيف المرحلة 3 تتبعاً محدود السعة لتنفيذ EE أثناء تشغيلات BIOS/ELF الطويلة: مخزن حلقي بسعة قابلة للضبط، وعدّاد إسقاط، وتصفية أحداث، وتصدير كامل للمدخلات المحتفظ بها. هذا **عرض تشخيصي**، وليس مفكّك تعليمات أو حلقة تنفيذ كاملة.

---

## Host API / واجهة المضيف

```cpp
struct TraceEntry { uint32_t pc; uint32_t instr; bool ok; char note[48]; };

std::vector<TraceEntry> lastTrace(size_t maxItems = 64) const;
void clearTrace();
void setTraceMax(size_t maxItems);   // clamped to [16, 65536]
size_t traceMax() const;
size_t traceEntryCount() const;      // currently retained entries
size_t traceDroppedCount() const;    // entries evicted from the ring buffer
std::string traceText(size_t maxItems = 16, bool eventsOnly = false) const;
std::string traceExportText(size_t maxItems = 0, bool eventsOnly = false) const;
```

- `traceText()` prints `trace_count=<retained> dropped=<evicted>` and the last `maxItems` entries.
- `traceText(..., true)` adds `filter=events` and keeps only errors and notable events (`EXC ...`, `breakpoint`, `exception-stop`, `cycle-stop`), skipping plain `run` entries.
- `traceExportText()` prints `trace_export count=<matching> shown=<exported> dropped=<evicted> capacity=<traceMax> filter=all|events` and exports **all retained entries** (`maxItems=0`), or the last `maxItems` when bounded. It never exceeds `traceMax_` — entries evicted earlier are counted in `dropped` only.

**AR:** `traceText()` يعرض آخر `maxItems` مدخلاً مع عدّاد الإسقاط. عند `eventsOnly=true` تُعرض الأخطاء والأحداث المهمة فقط. `traceExportText()` يصدّر كل المدخلات المحتفظ بها (ضمن `traceMax`) أو آخر `maxItems` منها، مع ترويسة توضح العدد والسعة وعدد الإسقاطات والفلتر.

---

## Android / أندرويد

**Diagnostics** buttons / أزرار شاشة التشخيص:

- **Show trace (last 32)** → `nativeGetTrace(32)`
- **Show trace events (last 32)** → `nativeGetTraceEvents(32)`
- **Export full trace (all retained)** → `nativeExportTrace(false)`
- **Export trace events (all retained)** → `nativeExportTrace(true)`
- **Clear trace** → `nativeClearTrace()` (resets entries and drop counter)
- **Set trace limit (1024)** → `nativeSetTraceMax(1024)`

---

## Host tests / اختبارات المضيف

- `test_emulator_trace_controls` — ring buffer eviction, clear, drop counter, `traceText`.
- `test_emulator_trace_capacity_and_intc_raise` — `setTraceMax` clamping [16, 65536] and trimming on shrink.
- `test_emulator_trace_events_filter_and_mmio_names` — event filter keeps breakpoints/exceptions and hides plain `run` entries.
- `test_emulator_trace_export_controls` — full export count/capacity/drop header, `maxItems` bound, events-only export, and empty export after clear.

All run automatically in GitHub Actions (`host-tests`).

**AR:** تعمل الاختبارات الأربعة تلقائياً في CI وتتحقق من السعة والإسقاط والتصفية والتصدير.

---

## Scope / النطاق

Trace diagnostics observe the currently implemented EE interpreter subset. They do **not** add full disassembly, symbol decoding, cycle-accurate scheduler alignment, or game compatibility.

**AR:** يراقب تتبع التشخيص مجموعة تعليمات EE المُنفّذة حالياً فقط. لا يضيف تفكيكاً كاملاً أو رموزاً أو محاذاة مجدول دقيقة أو توافق ألعاب.

These diagnostics are included in the [v0.1.0-alpha.2 diagnostic APK](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.2).  
**AR:** هذه التشخيصات متوفرة في [APK Alpha التشخيصي v0.1.0-alpha.2](https://github.com/mouadkennedy2001/RetroPS2/releases/tag/v0.1.0-alpha.2).
